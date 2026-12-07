#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QString>

// 通信协议：一行一条 JSON（NDJSON），UTF-8，'\n' 结尾。
// 设备 -> Qt：register / heartbeat / telemetry / state / command_ack / event
// Qt -> 设备：register_ack / command / error
namespace Protocol {

const int MaxFrameSize = 4096;

// 解析一帧（不含换行符），失败时通过 error 返回原因。
bool decode(const QByteArray &frame, QJsonObject *object, QString *error);

// 序列化一帧，自动追加 '\n'。
QByteArray encode(const QJsonObject &object);

// 日志用的单行摘要。
QString describe(const QJsonObject &object);

qint64 nowSec();

} // namespace Protocol

#endif // PROTOCOL_H
