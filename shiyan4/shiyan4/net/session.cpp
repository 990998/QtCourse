#include "session.h"

#include "core/protocol.h"

#include <QHostAddress>
#include <QTcpSocket>

Session::Session(QTcpSocket *socket, QObject *parent)
    : QObject(parent)
    , m_socket(socket)
{
    m_socket->setParent(this);
    connect(m_socket, &QTcpSocket::readyRead, this, &Session::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &Session::onDisconnected);
}

QString Session::peerAddress() const
{
    if (!m_socket)
        return QString();
    return QStringLiteral("%1:%2")
        .arg(m_socket->peerAddress().toString())
        .arg(m_socket->peerPort());
}

void Session::bindDevice(const QString &deviceId)
{
    m_deviceId = deviceId;
}

void Session::sendJson(const QJsonObject &object)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(Protocol::encode(object));
}

void Session::closeSession()
{
    if (m_socket && m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->disconnectFromHost();
}

void Session::onReadyRead()
{
    if (!m_socket)
        return;

    m_buffer += m_socket->readAll();

    // 防止对端不发送换行符导致缓冲区无限增长。
    if (m_buffer.size() > 64 * 1024) {
        emit protocolError(this, QString::fromUtf8(m_buffer.left(80)),
                           QStringLiteral("缓冲区超限，已清空"));
        m_buffer.clear();
        return;
    }

    while (true) {
        const int index = m_buffer.indexOf('\n');
        if (index < 0)
            break; // 半包，等下一次数据

        const QByteArray frame = m_buffer.left(index).trimmed();
        m_buffer.remove(0, index + 1);
        if (frame.isEmpty())
            continue;

        if (frame.size() > Protocol::MaxFrameSize) {
            emit protocolError(this, QString::fromUtf8(frame.left(80)),
                               QStringLiteral("单帧超过 %1 字节").arg(Protocol::MaxFrameSize));
            continue;
        }

        QJsonObject object;
        QString error;
        if (!Protocol::decode(frame, &object, &error)) {
            emit protocolError(this, QString::fromUtf8(frame.left(200)), error);
            continue;
        }

        emit frameReceived(this, object);
    }
}

void Session::onDisconnected()
{
    emit sessionClosed(this);
}
