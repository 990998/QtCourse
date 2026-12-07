#include "devicemanager.h"

#include "core/protocol.h"
#include "net/session.h"
#include "net/tcpserver.h"

#include <QTimer>

DeviceManager::DeviceManager(QObject *parent)
    : QObject(parent)
    , m_heartbeatTimer(new QTimer(this))
{
    m_heartbeatTimer->setInterval(1000);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &DeviceManager::checkHeartbeats);
    m_heartbeatTimer->start();
}

void DeviceManager::attachServer(TcpServer *server)
{
    connect(server, &TcpServer::sessionOpened, this, &DeviceManager::onSessionOpened);
    connect(server, &TcpServer::logMessage, this, &DeviceManager::logMessage);
}

QList<DeviceInfo> DeviceManager::devices() const
{
    return m_devices.values();
}

DeviceInfo DeviceManager::device(const QString &deviceId) const
{
    return m_devices.value(deviceId);
}

bool DeviceManager::sendCommand(const QString &deviceId, const QString &command,
                                const QJsonObject &params, int *seqOut)
{
    const auto it = m_devices.constFind(deviceId);
    if (it == m_devices.constEnd()) {
        emit logMessage(QStringLiteral("[下发失败] 设备 %1 不存在").arg(deviceId));
        return false;
    }
    if (!it->online) {
        emit logMessage(QStringLiteral("[下发失败] 设备 %1 离线，命令未发送").arg(deviceId));
        return false;
    }

    Session *session = m_sessions.value(deviceId, nullptr);
    if (!session) {
        emit logMessage(QStringLiteral("[下发失败] 设备 %1 没有活动连接").arg(deviceId));
        return false;
    }

    const int seq = ++m_commandSeq;
    QJsonObject cmd;
    cmd.insert(QStringLiteral("msg_type"), QStringLiteral("command"));
    cmd.insert(QStringLiteral("device_id"), deviceId);
    cmd.insert(QStringLiteral("command"), command);
    cmd.insert(QStringLiteral("params"), params);
    cmd.insert(QStringLiteral("seq"), seq);
    cmd.insert(QStringLiteral("timestamp"), Protocol::nowSec());
    session->sendJson(cmd);

    emit logMessage(QStringLiteral("[下发] %1 %2 seq=%3")
                        .arg(deviceId, command)
                        .arg(seq));
    if (seqOut)
        *seqOut = seq;
    return true;
}

void DeviceManager::onSessionOpened(Session *session)
{
    m_allSessions.insert(session);

    connect(session, &Session::frameReceived, this, &DeviceManager::onFrame);
    connect(session, &Session::protocolError, this,
            [this](Session *, const QString &raw, const QString &error) {
                emit logMessage(QStringLiteral("[协议错误] %1 | 原始报文: %2")
                                    .arg(error, raw));
            });
    connect(session, &Session::sessionClosed, this, &DeviceManager::onSessionClosed);

    emit logMessage(QStringLiteral("[连接] %1 已接入").arg(session->peerAddress()));
}

void DeviceManager::onSessionClosed(Session *session)
{
    m_allSessions.remove(session);

    const QString deviceId = session->deviceId();
    if (!deviceId.isEmpty() && m_sessions.value(deviceId) == session) {
        m_sessions.remove(deviceId);

        auto it = m_devices.find(deviceId);
        if (it != m_devices.end() && it->online) {
            it->online = false;
            emit logMessage(QStringLiteral("[离线] %1 连接断开").arg(deviceId));
            emit deviceUpdated(*it);
            emitStats();
        }
    }

    session->deleteLater();
}

void DeviceManager::onFrame(Session *session, const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("msg_type")).toString();

    if (type == QLatin1String("register"))
        handleRegister(session, object);
    else if (type == QLatin1String("heartbeat"))
        handleHeartbeat(session, object);
    else if (type == QLatin1String("telemetry"))
        handleTelemetry(session, object);
    else if (type == QLatin1String("state"))
        handleState(session, object);
    else if (type == QLatin1String("command_ack"))
        handleAck(session, object);
    else if (type == QLatin1String("event"))
        emit logMessage(QStringLiteral("[事件] %1").arg(Protocol::describe(object)));
    else
        emit logMessage(QStringLiteral("[忽略] 未知消息类型: %1").arg(Protocol::describe(object)));
}

void DeviceManager::handleRegister(Session *session, const QJsonObject &object)
{
    const QString deviceId = object.value(QStringLiteral("device_id")).toString().trimmed();
    if (deviceId.isEmpty()) {
        sendError(session, QStringLiteral("MISSING_DEVICE_ID"), QStringLiteral("register 缺少 device_id"));
        return;
    }

    Session *old = m_sessions.value(deviceId, nullptr);
    m_sessions.insert(deviceId, session);
    session->bindDevice(deviceId);
    if (old && old != session) {
        emit logMessage(QStringLiteral("[重复注册] %1 已存在，关闭旧连接").arg(deviceId));
        old->closeSession();
    }

    DeviceInfo info = m_devices.value(deviceId);
    info.id = deviceId;
    info.name = object.value(QStringLiteral("device_name")).toString(deviceId);
    info.type = object.value(QStringLiteral("device_type")).toString(QStringLiteral("unknown"));
    info.room = object.value(QStringLiteral("room")).toString(QStringLiteral("未分组"));
    info.fwVersion = object.value(QStringLiteral("fw_version")).toString();
    info.address = session->peerAddress();
    info.online = true;
    info.lastSeen = Protocol::nowSec();
    const int interval = object.value(QStringLiteral("heartbeat_interval")).toInt(5);
    info.heartbeatInterval = qBound(2, interval, 60);

    QJsonObject ack;
    ack.insert(QStringLiteral("msg_type"), QStringLiteral("register_ack"));
    ack.insert(QStringLiteral("device_id"), deviceId);
    ack.insert(QStringLiteral("heartbeat_interval"), info.heartbeatInterval);
    ack.insert(QStringLiteral("server_time"), Protocol::nowSec());
    ack.insert(QStringLiteral("seq"), object.value(QStringLiteral("seq")).toInt());
    session->sendJson(ack);

    emit logMessage(QStringLiteral("[注册] %1（%2 / %3）来自 %4")
                        .arg(deviceId, info.typeName(), info.room, info.address));
    updateDevice(info);
}

void DeviceManager::handleHeartbeat(Session *session, const QJsonObject &object)
{
    Q_UNUSED(object)
    const QString deviceId = session->deviceId();
    if (deviceId.isEmpty())
        return;

    auto it = m_devices.find(deviceId);
    if (it == m_devices.end())
        return;

    const bool wasOffline = !it->online;
    it->online = true;
    it->lastSeen = Protocol::nowSec();
    if (wasOffline) {
        emit logMessage(QStringLiteral("[恢复] %1 心跳恢复，重新在线").arg(deviceId));
        emitStats();
    }
    emit deviceUpdated(*it);
}

void DeviceManager::handleTelemetry(Session *session, const QJsonObject &object)
{
    const QString deviceId = session->deviceId();
    if (deviceId.isEmpty())
        return;

    auto it = m_devices.find(deviceId);
    if (it == m_devices.end())
        return;

    // 遥测只更新业务状态，不作为心跳依据；在线判定由 heartbeat 负责。
    const QJsonObject payload = object.value(QStringLiteral("payload")).toObject();
    it->state = payload;
    emit telemetryReceived(deviceId, payload);
    emit deviceUpdated(*it);
}

void DeviceManager::handleState(Session *session, const QJsonObject &object)
{
    const QString deviceId = session->deviceId();
    if (deviceId.isEmpty())
        return;

    auto it = m_devices.find(deviceId);
    if (it == m_devices.end())
        return;

    // 设备执行完命令后主动上报状态，以这里为准（而不是界面点击）。
    it->state = object.value(QStringLiteral("payload")).toObject();
    emit logMessage(QStringLiteral("[状态] %1 → %2")
                        .arg(deviceId, it->stateText()));
    emit deviceUpdated(*it);
    emit stateReported(deviceId);
}

void DeviceManager::handleAck(Session *session, const QJsonObject &object)
{
    const QString deviceId = session->deviceId();
    const int seq = object.value(QStringLiteral("seq")).toInt();
    const QString result = object.value(QStringLiteral("payload"))
                               .toObject()
                               .value(QStringLiteral("result"))
                               .toString(QStringLiteral("ok"));
    Q_UNUSED(session)
    emit logMessage(QStringLiteral("[应答] %1 seq=%2 result=%3")
                        .arg(deviceId)
                        .arg(seq)
                        .arg(result));
    emit commandAcked(deviceId, seq, result);
}

void DeviceManager::checkHeartbeats()
{
    const qint64 now = Protocol::nowSec();
    QList<DeviceInfo> changed;

    for (auto it = m_devices.begin(); it != m_devices.end(); ++it) {
        if (!it->online)
            continue;
        const qint64 timeout = qMax<qint64>(5, it->heartbeatInterval * 3);
        if (now - it->lastSeen > timeout) {
            it->online = false;
            changed.append(*it);
            emit logMessage(QStringLiteral("[超时] %1 超过 %2 秒无心跳，标记离线")
                                .arg(it->id)
                                .arg(timeout));
        }
    }

    for (const DeviceInfo &info : changed)
        emit deviceUpdated(info);
    if (!changed.isEmpty())
        emitStats();
}

void DeviceManager::updateDevice(const DeviceInfo &info)
{
    const bool isNew = !m_devices.contains(info.id);
    m_devices.insert(info.id, info);

    if (isNew)
        emit deviceAdded(info);
    else
        emit deviceUpdated(info);
    emitStats();
}

void DeviceManager::emitStats()
{
    int online = 0;
    for (auto it = m_devices.constBegin(); it != m_devices.constEnd(); ++it) {
        if (it->online)
            ++online;
    }
    emit statsChanged(online, m_devices.size());
}

void DeviceManager::sendError(Session *session, const QString &code, const QString &message)
{
    QJsonObject error;
    error.insert(QStringLiteral("msg_type"), QStringLiteral("error"));
    error.insert(QStringLiteral("code"), code);
    error.insert(QStringLiteral("message"), message);
    error.insert(QStringLiteral("timestamp"), Protocol::nowSec());
    session->sendJson(error);
    emit logMessage(QStringLiteral("[错误] %1: %2").arg(code, message));
}
