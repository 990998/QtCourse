#ifndef SESSION_H
#define SESSION_H

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

class QTcpSocket;

// 一条 TCP 连接的封装：负责拆帧、解码，并把帧交给上层。
class Session : public QObject
{
    Q_OBJECT
public:
    explicit Session(QTcpSocket *socket, QObject *parent = nullptr);

    QTcpSocket *socket() const { return m_socket; }
    QString peerAddress() const;
    QString deviceId() const { return m_deviceId; }
    void bindDevice(const QString &deviceId);
    void sendJson(const QJsonObject &object);
    void closeSession();

signals:
    void frameReceived(Session *session, const QJsonObject &object);
    void protocolError(Session *session, const QString &raw, const QString &error);
    void sessionClosed(Session *session);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *m_socket;
    QByteArray m_buffer;
    QString m_deviceId;
};

#endif // SESSION_H
