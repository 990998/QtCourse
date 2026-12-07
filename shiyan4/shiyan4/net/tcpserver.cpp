#include "tcpserver.h"

#include "session.h"

#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>

TcpServer::TcpServer(QObject *parent)
    : QObject(parent)
    , m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection, this, &TcpServer::onNewConnection);
}

bool TcpServer::start(quint16 port, QString *error)
{
    stop();

    if (!m_server->listen(QHostAddress::Any, port)) {
        if (error)
            *error = m_server->errorString();
        emit logMessage(QStringLiteral("[监听失败] %1").arg(m_server->errorString()));
        return false;
    }

    emit logMessage(QStringLiteral("[监听] 端口 %1 已启动，等待设备接入")
                        .arg(m_server->serverPort()));
    return true;
}

void TcpServer::stop()
{
    if (!m_server->isListening())
        return;

    m_server->close();
    const QList<Session *> sessions = m_sessions.values();
    for (Session *session : sessions)
        session->closeSession();
    emit logMessage(QStringLiteral("[监听] 已停止"));
}

bool TcpServer::isListening() const
{
    return m_server->isListening();
}

quint16 TcpServer::port() const
{
    return m_server->serverPort();
}

void TcpServer::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        Session *session = new Session(socket, this);
        m_sessions.insert(session);

        connect(session, &Session::sessionClosed, this, [this](Session *closed) {
            m_sessions.remove(closed);
            emit sessionClosed(closed);
        });

        emit sessionOpened(session);
    }
}
