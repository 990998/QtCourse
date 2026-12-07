#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <QObject>
#include <QSet>
#include <QString>

class QTcpServer;
class Session;

// 监听端口、接受连接，为每条连接创建 Session。
class TcpServer : public QObject
{
    Q_OBJECT
public:
    explicit TcpServer(QObject *parent = nullptr);

    bool start(quint16 port, QString *error = nullptr);
    void stop();
    bool isListening() const;
    quint16 port() const;

signals:
    void sessionOpened(Session *session);
    void sessionClosed(Session *session);
    void logMessage(const QString &text);

private slots:
    void onNewConnection();

private:
    QTcpServer *m_server;
    QSet<Session *> m_sessions;
};

#endif // TCPSERVER_H
