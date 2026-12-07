#ifndef VIRTUALDEVICE_H
#define VIRTUALDEVICE_H

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

class QTcpSocket;
class QTimer;

// 一台虚拟设备：独立 TCP 连接、注册、心跳、上报、命令应答与故障注入。
class VirtualDevice : public QObject
{
    Q_OBJECT
public:
    struct Config {
        QString id;
        QString name;
        QString type;   // light / curtain / ac / sensor
        QString room;
        QString host;
        quint16 port = 9000;
    };

    explicit VirtualDevice(const Config &config, QObject *parent = nullptr);

    void start();
    void stop();
    void forceDisconnect();
    void setHeartbeatPaused(bool paused);
    void setNoAck(bool noAck);
    void setSimulateAlarm(bool enabled);
    void setSuspended(bool suspended);
    bool isSuspended() const { return m_suspended; }
    void sendInvalidFrame();

    QString id() const { return m_config.id; }
    QString name() const { return m_config.name; }
    QString type() const { return m_config.type; }
    QString typeName() const;
    bool isOnline() const;
    QString stateText() const;

signals:
    void logMessage(const QString &text);
    void stateChanged();

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void sendHeartbeat();
    void sendTelemetry();
    void onMotionTick();
    void tryReconnect();

private:
    void initState();
    void sendRegister();
    void sendState();
    void sendJson(const QJsonObject &object);
    void handleCommand(const QJsonObject &command);
    void startCurtainMotion(int targetPosition);
    int nextSeq();

    Config m_config;
    QTcpSocket *m_socket;
    QTimer *m_heartbeatTimer;
    QTimer *m_telemetryTimer;
    QTimer *m_motionTimer;
    QTimer *m_reconnectTimer;
    QByteArray m_buffer;
    QJsonObject m_state;
    int m_seq = 0;
    int m_targetPosition = 0;
    QString m_motionDirection;
    bool m_running = false;
    bool m_heartbeatPaused = false;
    bool m_noAck = false;
    bool m_simulateAlarm = false;
    bool m_suspended = false;
};

#endif // VIRTUALDEVICE_H
