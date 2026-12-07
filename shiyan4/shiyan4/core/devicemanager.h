#ifndef DEVICEMANAGER_H
#define DEVICEMANAGER_H

#include "core/devicestate.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>

class QTimer;
class Session;
class TcpServer;

// 设备注册表 + 心跳超时 + 命令下发。
class DeviceManager : public QObject
{
    Q_OBJECT
public:
    explicit DeviceManager(QObject *parent = nullptr);

    void attachServer(TcpServer *server);

    QList<DeviceInfo> devices() const;
    DeviceInfo device(const QString &deviceId) const;

    // 返回是否成功发出（设备离线/不存在时返回 false）。
    bool sendCommand(const QString &deviceId, const QString &command,
                     const QJsonObject &params, int *seqOut = nullptr);

signals:
    void deviceAdded(const DeviceInfo &info);
    void deviceUpdated(const DeviceInfo &info);
    void stateReported(const QString &deviceId);
    void telemetryReceived(const QString &deviceId, const QJsonObject &payload);
    void commandAcked(const QString &deviceId, int seq, const QString &result);
    void statsChanged(int online, int total);
    void logMessage(const QString &text);

private slots:
    void onSessionOpened(Session *session);
    void onSessionClosed(Session *session);
    void onFrame(Session *session, const QJsonObject &object);
    void checkHeartbeats();

private:
    void handleRegister(Session *session, const QJsonObject &object);
    void handleHeartbeat(Session *session, const QJsonObject &object);
    void handleTelemetry(Session *session, const QJsonObject &object);
    void handleState(Session *session, const QJsonObject &object);
    void handleAck(Session *session, const QJsonObject &object);

    void updateDevice(const DeviceInfo &info);
    void emitStats();
    void sendError(Session *session, const QString &code, const QString &message);

    QHash<QString, DeviceInfo> m_devices;   // deviceId -> 设备信息
    QHash<QString, Session *> m_sessions;   // deviceId -> 当前连接
    QSet<Session *> m_allSessions;
    QTimer *m_heartbeatTimer;
    int m_commandSeq = 1000;
};

#endif // DEVICEMANAGER_H
