#ifndef SCENERUNNER_H
#define SCENERUNNER_H

#include "core/scenemodel.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

class QTimer;
class DataService;
class DeviceManager;

// 场景执行状态机：按 scene_action 顺序下发命令，
// 等 command_ack 与 state 上报，超时重试一次，最后汇总结果。
class SceneRunner : public QObject
{
    Q_OBJECT
public:
    enum ActionStatus {
        Waiting = 0,
        Sending,
        Acked,
        Success,
        Timeout,
        Offline,
        Failed,
        NoState
    };

    explicit SceneRunner(DeviceManager *manager, DataService *data,
                         QObject *parent = nullptr);

    bool isRunning() const { return m_running; }
    void start(int sceneId);

signals:
    void runStarted(int totalActions);
    void actionStateChanged(int index, const QString &deviceId, const QString &command,
                            int status, const QString &message);
    void runFinished(const QString &summary, int successCount, int failCount);
    void logMessage(const QString &text);

private slots:
    void startNextAction();
    void executeAction(int index, const SceneAction &action);
    void onAck(const QString &deviceId, int seq, const QString &result);
    void onStateReported(const QString &deviceId);
    void onAckTimeout();
    void onStateTimeout();

private:
    void markFailed(int index, int status, const QString &message);
    void scheduleNext();
    void finishRun();

    DeviceManager *m_manager;
    DataService *m_data;
    QTimer *m_ackTimer;
    QTimer *m_stateTimer;

    QList<SceneAction> m_actions;
    int m_sceneId = 0;
    QString m_sceneName;
    int m_runId = 0;
    int m_nextIndex = 0;
    int m_currentIndex = -1;
    SceneAction m_current;
    int m_currentSeq = 0;
    int m_retries = 0;
    int m_phase = 0; // 0 idle, 1 sending, 2 acked
    int m_successCount = 0;
    int m_failCount = 0;
    QStringList m_failures;
    bool m_running = false;
};

#endif // SCENERUNNER_H
