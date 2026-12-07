#include "scennerunner.h"

#include "core/devicemanager.h"
#include "data/dataservice.h"

#include <QTimer>

namespace {

QString taskStatusKey(int sceneStatus)
{
    switch (sceneStatus) {
    case SceneRunner::Success:
    case SceneRunner::NoState:
        return QStringLiteral("success");
    case SceneRunner::Timeout:
        return QStringLiteral("timeout");
    case SceneRunner::Offline:
        return QStringLiteral("offline");
    default:
        return QStringLiteral("failed");
    }
}

} // namespace

SceneRunner::SceneRunner(DeviceManager *manager, DataService *data, QObject *parent)
    : QObject(parent)
    , m_manager(manager)
    , m_data(data)
    , m_ackTimer(new QTimer(this))
    , m_stateTimer(new QTimer(this))
{
    m_ackTimer->setSingleShot(true);
    m_stateTimer->setSingleShot(true);
    connect(m_ackTimer, &QTimer::timeout, this, &SceneRunner::onAckTimeout);
    connect(m_stateTimer, &QTimer::timeout, this, &SceneRunner::onStateTimeout);

    connect(m_manager, &DeviceManager::commandAcked, this, &SceneRunner::onAck);
    connect(m_manager, &DeviceManager::stateReported, this, &SceneRunner::onStateReported);
}

void SceneRunner::start(int sceneId)
{
    if (m_running)
        return;

    const Scene scene = m_data->scene(sceneId);
    m_actions = m_data->actions(sceneId);
    if (m_actions.isEmpty()) {
        emit logMessage(QStringLiteral("[场景] %1 没有配置动作").arg(scene.name));
        emit runFinished(QStringLiteral("场景没有配置动作"), 0, 0);
        return;
    }

    m_sceneId = sceneId;
    m_sceneName = scene.name.isEmpty() ? QString::number(sceneId) : scene.name;
    m_runId = m_data->createRun(sceneId, m_sceneName);
    m_nextIndex = 0;
    m_currentIndex = -1;
    m_currentSeq = 0;
    m_retries = 0;
    m_phase = 0;
    m_successCount = 0;
    m_failCount = 0;
    m_failures.clear();
    m_running = true;

    emit logMessage(QStringLiteral("[场景] 开始执行“%1”，共 %2 个动作")
                        .arg(m_sceneName)
                        .arg(m_actions.size()));
    emit runStarted(m_actions.size());

    QTimer::singleShot(150, this, &SceneRunner::startNextAction);
}

void SceneRunner::startNextAction()
{
    if (!m_running)
        return;

    if (m_nextIndex >= m_actions.size()) {
        finishRun();
        return;
    }

    const int index = m_nextIndex++;
    const SceneAction action = m_actions.at(index);
    emit actionStateChanged(index, action.deviceId, action.command, Waiting,
                            QStringLiteral("排队中"));

    QTimer::singleShot(qMax(0, action.delayMs), this, [this, index, action] {
        executeAction(index, action);
    });
}

void SceneRunner::executeAction(int index, const SceneAction &action)
{
    if (!m_running)
        return;

    m_current = action;
    m_currentIndex = index;
    m_currentSeq = 0;
    m_retries = 0;
    m_phase = 1; // sending

    const DeviceInfo info = m_manager->device(action.deviceId);
    if (info.id.isEmpty() || !info.online) {
        markFailed(index, Offline, QStringLiteral("设备离线，已跳过"));
        return;
    }

    int seq = 0;
    if (!m_manager->sendCommand(action.deviceId, action.command, action.params, &seq)) {
        markFailed(index, Failed, QStringLiteral("命令下发失败"));
        return;
    }

    m_currentSeq = seq;
    if (m_runId > 0)
        m_data->addCommandTask(seq, m_runId, action.deviceId, action.command, action.params);

    m_ackTimer->start(2500);
    emit actionStateChanged(index, action.deviceId, action.command, Sending,
                            QStringLiteral("已下发，等待应答"));
}

void SceneRunner::onAck(const QString &deviceId, int seq, const QString &result)
{
    if (!m_running || m_phase != 1)
        return;
    if (deviceId != m_current.deviceId || seq != m_currentSeq)
        return;

    if (result != QLatin1String("ok")) {
        markFailed(m_currentIndex, Failed,
                   QStringLiteral("设备拒绝执行：%1").arg(result));
        return;
    }

    m_phase = 2; // acked
    m_ackTimer->stop();
    if (m_runId > 0)
        m_data->updateCommandTask(m_currentSeq, QStringLiteral("acked"), m_retries);

    m_stateTimer->start(3000);
    emit actionStateChanged(m_currentIndex, m_current.deviceId, m_current.command, Acked,
                            QStringLiteral("已应答，等待状态回报"));
}

void SceneRunner::onStateReported(const QString &deviceId)
{
    if (!m_running)
        return;
    if (deviceId != m_current.deviceId)
        return;
    if (m_phase != 1 && m_phase != 2)
        return;

    m_phase = 0;
    m_ackTimer->stop();
    m_stateTimer->stop();
    ++m_successCount;
    if (m_runId > 0 && m_currentSeq > 0)
        m_data->updateCommandTask(m_currentSeq, QStringLiteral("success"), m_retries);

    emit actionStateChanged(m_currentIndex, m_current.deviceId, m_current.command, Success,
                            QStringLiteral("执行成功"));
    emit logMessage(QStringLiteral("[场景] %1 %2 执行成功")
                        .arg(m_current.deviceId, m_current.command));
    scheduleNext();
}

void SceneRunner::onAckTimeout()
{
    if (!m_running || m_phase != 1)
        return;

    if (m_retries == 0) {
        m_retries = 1;
        if (m_runId > 0 && m_currentSeq > 0)
            m_data->updateCommandTask(m_currentSeq, QStringLiteral("retry"), 1,
                                      QStringLiteral("ack timeout, retrying"));
        m_phase = 0;

        int seq = 0;
        if (!m_manager->sendCommand(m_current.deviceId, m_current.command,
                                    m_current.params, &seq)) {
            markFailed(m_currentIndex, Timeout, QStringLiteral("重试下发失败"));
            return;
        }

        m_currentSeq = seq;
        m_phase = 1;
        if (m_runId > 0)
            m_data->addCommandTask(seq, m_runId, m_current.deviceId,
                                   m_current.command, m_current.params);
        m_data->updateCommandTask(seq, QStringLiteral("sent"), 1);

        m_ackTimer->start(2500);
        emit actionStateChanged(m_currentIndex, m_current.deviceId, m_current.command,
                                Sending, QStringLiteral("应答超时，已重试一次"));
        emit logMessage(QStringLiteral("[场景] %1 应答超时，重试一次").arg(m_current.deviceId));
        return;
    }

    markFailed(m_currentIndex, Timeout, QStringLiteral("超时未应答"));
}

void SceneRunner::onStateTimeout()
{
    if (!m_running || m_phase != 2)
        return;

    // 设备已经应答，但没有主动上报状态：按“已应答”记为成功并给出提示。
    m_phase = 0;
    ++m_successCount;
    if (m_runId > 0 && m_currentSeq > 0)
        m_data->updateCommandTask(m_currentSeq, QStringLiteral("success"), m_retries,
                                  QStringLiteral("no state report"));

    emit actionStateChanged(m_currentIndex, m_current.deviceId, m_current.command, NoState,
                            QStringLiteral("已应答，未收到状态回报"));
    emit logMessage(QStringLiteral("[场景] %1 已应答但未上报状态").arg(m_current.deviceId));
    scheduleNext();
}

void SceneRunner::markFailed(int index, int status, const QString &message)
{
    m_phase = 0;
    m_ackTimer->stop();
    m_stateTimer->stop();
    ++m_failCount;
    if (!m_current.deviceId.isEmpty())
        m_failures.append(m_current.deviceId);

    if (m_runId > 0 && m_currentSeq > 0)
        m_data->updateCommandTask(m_currentSeq, taskStatusKey(status), m_retries, message);

    emit actionStateChanged(index, m_current.deviceId, m_current.command, status, message);
    emit logMessage(QStringLiteral("[场景] %1 %2 失败：%3")
                        .arg(m_current.deviceId, m_current.command, message));
    scheduleNext();
}

void SceneRunner::scheduleNext()
{
    QTimer::singleShot(350, this, &SceneRunner::startNextAction);
}

void SceneRunner::finishRun()
{
    m_running = false;
    m_phase = 0;
    m_ackTimer->stop();
    m_stateTimer->stop();

    QString summary = QStringLiteral("%1：%2/%3 成功")
                          .arg(m_sceneName)
                          .arg(m_successCount)
                          .arg(m_actions.size());
    if (!m_failures.isEmpty())
        summary += QStringLiteral("，失败：%1").arg(m_failures.join(QStringLiteral("、")));

    if (m_runId > 0) {
        m_data->finishRun(m_runId,
                          m_failCount == 0 ? QStringLiteral("success")
                                           : QStringLiteral("partial"),
                          summary);
    }

    emit logMessage(QStringLiteral("[场景] 执行结束：%1").arg(summary));
    emit runFinished(summary, m_successCount, m_failCount);
}
