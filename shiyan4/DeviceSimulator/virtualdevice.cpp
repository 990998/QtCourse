#include "virtualdevice.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QRandomGenerator>
#include <QTcpSocket>
#include <QTimer>

VirtualDevice::VirtualDevice(const Config &config, QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_socket(new QTcpSocket(this))
    , m_heartbeatTimer(new QTimer(this))
    , m_telemetryTimer(new QTimer(this))
    , m_motionTimer(new QTimer(this))
    , m_reconnectTimer(new QTimer(this))
{
    initState();

    connect(m_socket, &QTcpSocket::connected, this, &VirtualDevice::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &VirtualDevice::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &VirtualDevice::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, [this](QAbstractSocket::SocketError) {
                emit logMessage(QStringLiteral("连接错误: %1").arg(m_socket->errorString()));
            });

    m_heartbeatTimer->setInterval(5000);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &VirtualDevice::sendHeartbeat);

    m_telemetryTimer->setInterval(2000);
    connect(m_telemetryTimer, &QTimer::timeout, this, &VirtualDevice::sendTelemetry);

    m_motionTimer->setInterval(200);
    connect(m_motionTimer, &QTimer::timeout, this, &VirtualDevice::onMotionTick);

    m_reconnectTimer->setInterval(3000);
    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout, this, &VirtualDevice::tryReconnect);
}

void VirtualDevice::start()
{
    if (m_suspended)
        return;
    m_running = true;
    if (m_socket->state() == QAbstractSocket::UnconnectedState)
        m_socket->connectToHost(m_config.host, m_config.port);
}

void VirtualDevice::stop()
{
    m_running = false;
    m_heartbeatTimer->stop();
    m_telemetryTimer->stop();
    m_motionTimer->stop();
    m_reconnectTimer->stop();
    m_socket->abort();
    emit stateChanged();
}

void VirtualDevice::forceDisconnect()
{
    emit logMessage(QStringLiteral("模拟断线"));
    m_socket->abort();
    if (m_running)
        m_reconnectTimer->start();
}

void VirtualDevice::setHeartbeatPaused(bool paused)
{
    m_heartbeatPaused = paused;
    if (paused) {
        m_heartbeatTimer->stop();
        emit logMessage(QStringLiteral("心跳已暂停"));
    } else if (m_running && m_socket->state() == QAbstractSocket::ConnectedState) {
        m_heartbeatTimer->start();
        emit logMessage(QStringLiteral("心跳已恢复"));
    }
}

void VirtualDevice::setNoAck(bool noAck)
{
    m_noAck = noAck;
    emit logMessage(noAck ? QStringLiteral("开启“不应答命令”")
                          : QStringLiteral("关闭“不应答命令”"));
}

void VirtualDevice::sendInvalidFrame()
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write("this is not a valid json frame\n");
    emit logMessage(QStringLiteral("已发送一帧非法 JSON"));
}

void VirtualDevice::setSuspended(bool suspended)
{
    if (m_suspended == suspended)
        return;
    m_suspended = suspended;

    if (suspended) {
        m_reconnectTimer->stop();
        m_heartbeatTimer->stop();
        m_telemetryTimer->stop();
        m_motionTimer->stop();
        m_socket->abort();
        emit logMessage(QStringLiteral("设备已挂起（模拟离线）"));
    } else {
        emit logMessage(QStringLiteral("设备恢复连接"));
        if (m_running)
            start();
    }
    emit stateChanged();
}

void VirtualDevice::setSimulateAlarm(bool enabled)
{
    if (m_simulateAlarm == enabled)
        return;
    m_simulateAlarm = enabled;

    if (m_config.type == QLatin1String("sensor")) {
        if (enabled) {
            m_state.insert(QStringLiteral("temperature"), 31.8);
            m_state.insert(QStringLiteral("humidity"), 78.0);
            emit logMessage(QStringLiteral("模拟温湿度超限：约 32℃ / 78%"));
        } else {
            m_state.insert(QStringLiteral("temperature"), 25.5);
            m_state.insert(QStringLiteral("humidity"), 55.0);
            emit logMessage(QStringLiteral("恢复正常温湿度：约 25.5℃ / 55%"));
        }
        sendTelemetry();
    }
}

QString VirtualDevice::typeName() const
{
    if (m_config.type == QLatin1String("light"))
        return QStringLiteral("灯光");
    if (m_config.type == QLatin1String("curtain"))
        return QStringLiteral("窗帘");
    if (m_config.type == QLatin1String("ac"))
        return QStringLiteral("空调");
    if (m_config.type == QLatin1String("sensor"))
        return QStringLiteral("传感器");
    return m_config.type;
}

bool VirtualDevice::isOnline() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

QString VirtualDevice::stateText() const
{
    if (m_config.type == QLatin1String("light")) {
        return m_state.value(QStringLiteral("power")).toBool(false)
                   ? QStringLiteral("开启")
                   : QStringLiteral("关闭");
    }
    if (m_config.type == QLatin1String("curtain")) {
        const int position = m_state.value(QStringLiteral("position")).toInt(0);
        const QString motion = m_state.value(QStringLiteral("motion")).toString(QStringLiteral("idle"));
        if (motion == QLatin1String("opening"))
            return QStringLiteral("打开中 %1%").arg(position);
        if (motion == QLatin1String("closing"))
            return QStringLiteral("关闭中 %1%").arg(position);
        return QStringLiteral("开度 %1%").arg(position);
    }
    if (m_config.type == QLatin1String("ac")) {
        if (!m_state.value(QStringLiteral("power")).toBool(false))
            return QStringLiteral("关闭");
        return QStringLiteral("制冷 %1℃")
            .arg(m_state.value(QStringLiteral("target_temp")).toInt(26));
    }
    if (m_config.type == QLatin1String("sensor")) {
        return QStringLiteral("%1℃ / %2%")
            .arg(m_state.value(QStringLiteral("temperature")).toDouble(), 0, 'f', 1)
            .arg(m_state.value(QStringLiteral("humidity")).toDouble(), 0, 'f', 0);
    }
    return QStringLiteral("-");
}

void VirtualDevice::initState()
{
    if (m_config.type == QLatin1String("light")) {
        m_state = QJsonObject{{QStringLiteral("power"), false},
                              {QStringLiteral("brightness"), 100}};
    } else if (m_config.type == QLatin1String("curtain")) {
        m_state = QJsonObject{{QStringLiteral("position"), 0},
                              {QStringLiteral("motion"), QStringLiteral("idle")}};
    } else if (m_config.type == QLatin1String("ac")) {
        m_state = QJsonObject{{QStringLiteral("power"), false},
                              {QStringLiteral("mode"), QStringLiteral("cool")},
                              {QStringLiteral("target_temp"), 26},
                              {QStringLiteral("fan"), QStringLiteral("auto")}};
    } else if (m_config.type == QLatin1String("sensor")) {
        m_state = QJsonObject{{QStringLiteral("temperature"), 25.5},
                              {QStringLiteral("humidity"), 55.0},
                              {QStringLiteral("illuminance"), 320}};
    }
}

void VirtualDevice::onConnected()
{
    m_reconnectTimer->stop();
    m_buffer.clear();
    sendRegister();
    if (!m_heartbeatPaused)
        m_heartbeatTimer->start();
    if (m_config.type == QLatin1String("sensor"))
        m_telemetryTimer->start();

    emit logMessage(QStringLiteral("已连接并完成注册"));
    emit stateChanged();
}

void VirtualDevice::onDisconnected()
{
    m_heartbeatTimer->stop();
    m_telemetryTimer->stop();
    m_motionTimer->stop();

    emit logMessage(QStringLiteral("连接已断开"));
    emit stateChanged();

    if (m_running && !m_suspended)
        m_reconnectTimer->start();
}

void VirtualDevice::tryReconnect()
{
    if (m_running && !m_suspended
        && m_socket->state() == QAbstractSocket::UnconnectedState) {
        m_socket->connectToHost(m_config.host, m_config.port);
    }
}

void VirtualDevice::onReadyRead()
{
    m_buffer += m_socket->readAll();
    while (true) {
        const int index = m_buffer.indexOf('\n');
        if (index < 0)
            break;

        const QByteArray frame = m_buffer.left(index).trimmed();
        m_buffer.remove(0, index + 1);
        if (frame.isEmpty())
            continue;

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(frame, &error);
        if (error.error != QJsonParseError::NoError)
            continue;

        const QJsonObject object = doc.object();
        const QString type = object.value(QStringLiteral("msg_type")).toString();
        if (type == QLatin1String("command"))
            handleCommand(object);
        else if (type == QLatin1String("register_ack"))
            emit logMessage(QStringLiteral("注册应答已收到"));
        else if (type == QLatin1String("error"))
            emit logMessage(QStringLiteral("服务器错误: %1")
                                .arg(object.value(QStringLiteral("message")).toString()));
    }
}

void VirtualDevice::sendRegister()
{
    QJsonObject object;
    object.insert(QStringLiteral("msg_type"), QStringLiteral("register"));
    object.insert(QStringLiteral("device_id"), m_config.id);
    object.insert(QStringLiteral("device_name"), m_config.name);
    object.insert(QStringLiteral("device_type"), m_config.type);
    object.insert(QStringLiteral("room"), m_config.room);
    object.insert(QStringLiteral("fw_version"), QStringLiteral("1.0.0"));
    object.insert(QStringLiteral("heartbeat_interval"), 5);
    object.insert(QStringLiteral("timestamp"), QDateTime::currentSecsSinceEpoch());
    object.insert(QStringLiteral("seq"), nextSeq());
    sendJson(object);
}

void VirtualDevice::sendHeartbeat()
{
    if (!isOnline() || m_heartbeatPaused)
        return;

    QJsonObject payload;
    payload.insert(QStringLiteral("rssi"), -50 - int(QRandomGenerator::global()->bounded(20)));

    QJsonObject object;
    object.insert(QStringLiteral("msg_type"), QStringLiteral("heartbeat"));
    object.insert(QStringLiteral("device_id"), m_config.id);
    object.insert(QStringLiteral("timestamp"), QDateTime::currentSecsSinceEpoch());
    object.insert(QStringLiteral("seq"), nextSeq());
    object.insert(QStringLiteral("payload"), payload);
    sendJson(object);
}

void VirtualDevice::sendTelemetry()
{
    if (!isOnline() || m_config.type != QLatin1String("sensor"))
        return;

    double temperature = m_state.value(QStringLiteral("temperature")).toDouble(25.5);
    double humidity = m_state.value(QStringLiteral("humidity")).toDouble(55.0);
    if (m_simulateAlarm) {
        temperature = 31.5 + (int(QRandomGenerator::global()->bounded(11)) - 5) / 10.0;
        humidity = 78.0 + (int(QRandomGenerator::global()->bounded(11)) - 5) / 5.0;
        temperature = qBound(30.5, temperature, 33.0);
        humidity = qBound(76.0, humidity, 82.0);
    } else {
        temperature += (int(QRandomGenerator::global()->bounded(11)) - 5) / 10.0;
        humidity += (int(QRandomGenerator::global()->bounded(11)) - 5) / 5.0;
        temperature = qBound(18.0, temperature, 35.0);
        humidity = qBound(30.0, humidity, 80.0);
    }
    m_state.insert(QStringLiteral("temperature"), temperature);
    m_state.insert(QStringLiteral("humidity"), humidity);

    QJsonObject object;
    object.insert(QStringLiteral("msg_type"), QStringLiteral("telemetry"));
    object.insert(QStringLiteral("device_id"), m_config.id);
    object.insert(QStringLiteral("timestamp"), QDateTime::currentSecsSinceEpoch());
    object.insert(QStringLiteral("seq"), nextSeq());
    object.insert(QStringLiteral("payload"), m_state);
    sendJson(object);

    emit stateChanged();
}

void VirtualDevice::handleCommand(const QJsonObject &command)
{
    const QString name = command.value(QStringLiteral("command")).toString();
    const QJsonObject params = command.value(QStringLiteral("params")).toObject();
    const int seq = command.value(QStringLiteral("seq")).toInt();

    bool supported = false;
    if (m_config.type == QLatin1String("light"))
        supported = (name == QLatin1String("set_power")
                     || name == QLatin1String("set_brightness"));
    else if (m_config.type == QLatin1String("curtain"))
        supported = (name == QLatin1String("set_position"));
    else if (m_config.type == QLatin1String("ac"))
        supported = (name == QLatin1String("set_power")
                     || name == QLatin1String("set_ac"));

    if (!supported) {
        QJsonObject payload;
        payload.insert(QStringLiteral("result"), QStringLiteral("unsupported"));
        QJsonObject ack;
        ack.insert(QStringLiteral("msg_type"), QStringLiteral("command_ack"));
        ack.insert(QStringLiteral("device_id"), m_config.id);
        ack.insert(QStringLiteral("seq"), seq);
        ack.insert(QStringLiteral("payload"), payload);
        sendJson(ack);
        emit logMessage(QStringLiteral("不支持的命令: %1").arg(name));
        return;
    }

    if (m_noAck) {
        emit logMessage(QStringLiteral("收到命令 %1，但按要求不应答").arg(name));
        return;
    }

    QJsonObject payload;
    payload.insert(QStringLiteral("result"), QStringLiteral("ok"));
    QJsonObject ack;
    ack.insert(QStringLiteral("msg_type"), QStringLiteral("command_ack"));
    ack.insert(QStringLiteral("device_id"), m_config.id);
    ack.insert(QStringLiteral("seq"), seq);
    ack.insert(QStringLiteral("payload"), payload);
    sendJson(ack);

    if (m_config.type == QLatin1String("light")) {
        if (name == QLatin1String("set_power"))
            m_state.insert(QStringLiteral("power"), params.value(QStringLiteral("on")).toBool());
        else if (name == QLatin1String("set_brightness"))
            m_state.insert(QStringLiteral("brightness"),
                           qBound(0, params.value(QStringLiteral("value")).toInt(100), 100));
        QTimer::singleShot(300, this, &VirtualDevice::sendState);
    } else if (m_config.type == QLatin1String("ac")) {
        if (name == QLatin1String("set_power")) {
            m_state.insert(QStringLiteral("power"), params.value(QStringLiteral("on")).toBool());
        } else if (name == QLatin1String("set_ac")) {
            if (params.contains(QStringLiteral("on")))
                m_state.insert(QStringLiteral("power"), params.value(QStringLiteral("on")).toBool(true));
            if (params.contains(QStringLiteral("mode")))
                m_state.insert(QStringLiteral("mode"), params.value(QStringLiteral("mode")).toString());
            if (params.contains(QStringLiteral("target_temp")))
                m_state.insert(QStringLiteral("target_temp"),
                               qBound(16, params.value(QStringLiteral("target_temp")).toInt(26), 30));
            if (params.contains(QStringLiteral("fan")))
                m_state.insert(QStringLiteral("fan"), params.value(QStringLiteral("fan")).toString());
        }
        // 模拟压缩机启动耗时。
        QTimer::singleShot(800, this, &VirtualDevice::sendState);
    } else if (m_config.type == QLatin1String("curtain")) {
        startCurtainMotion(qBound(0, params.value(QStringLiteral("position")).toInt(), 100));
    }

    emit logMessage(QStringLiteral("执行命令 %1(seq=%2)").arg(name).arg(seq));
}

void VirtualDevice::startCurtainMotion(int targetPosition)
{
    m_targetPosition = targetPosition;
    const int current = m_state.value(QStringLiteral("position")).toInt(0);

    if (current == m_targetPosition) {
        sendState();
        return;
    }

    m_motionDirection = (m_targetPosition > current) ? QStringLiteral("opening")
                                                     : QStringLiteral("closing");
    m_state.insert(QStringLiteral("motion"), m_motionDirection);
    m_motionTimer->start();
    sendState();
}

void VirtualDevice::onMotionTick()
{
    int position = m_state.value(QStringLiteral("position")).toInt(0);
    if (m_motionDirection == QLatin1String("opening"))
        position += 10;
    else
        position -= 10;

    const bool finished = (m_motionDirection == QLatin1String("opening"))
                              ? (position >= m_targetPosition)
                              : (position <= m_targetPosition);
    if (finished)
        position = m_targetPosition;

    m_state.insert(QStringLiteral("position"), position);
    if (finished) {
        m_motionTimer->stop();
        m_state.insert(QStringLiteral("motion"), QStringLiteral("idle"));
        m_motionDirection.clear();
    }

    sendState();
}

void VirtualDevice::sendState()
{
    QJsonObject object;
    object.insert(QStringLiteral("msg_type"), QStringLiteral("state"));
    object.insert(QStringLiteral("device_id"), m_config.id);
    object.insert(QStringLiteral("timestamp"), QDateTime::currentSecsSinceEpoch());
    object.insert(QStringLiteral("seq"), nextSeq());
    object.insert(QStringLiteral("payload"), m_state);
    sendJson(object);

    emit stateChanged();
}

void VirtualDevice::sendJson(const QJsonObject &object)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    QByteArray frame = QJsonDocument(object).toJson(QJsonDocument::Compact);
    frame.append('\n');
    m_socket->write(frame);
}

int VirtualDevice::nextSeq()
{
    return ++m_seq;
}
