#include "protocol.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonParseError>

namespace Protocol {

bool decode(const QByteArray &frame, QJsonObject *object, QString *error)
{
    if (frame.isEmpty()) {
        if (error)
            *error = QStringLiteral("空帧");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(frame, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error) {
            *error = QStringLiteral("JSON 解析失败(offset=%1): %2")
                         .arg(parseError.offset)
                         .arg(parseError.errorString());
        }
        return false;
    }
    if (!doc.isObject()) {
        if (error)
            *error = QStringLiteral("报文不是 JSON 对象");
        return false;
    }

    const QJsonObject obj = doc.object();
    if (obj.value(QStringLiteral("msg_type")).toString().isEmpty()) {
        if (error)
            *error = QStringLiteral("缺少 msg_type");
        return false;
    }
    if (obj.contains(QStringLiteral("device_id"))
        && obj.value(QStringLiteral("device_id")).toString().trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("device_id 为空");
        return false;
    }

    if (object)
        *object = obj;
    return true;
}

QByteArray encode(const QJsonObject &object)
{
    QByteArray frame = QJsonDocument(object).toJson(QJsonDocument::Compact);
    frame.append('\n');
    return frame;
}

QString describe(const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("msg_type")).toString();
    const QString device = object.value(QStringLiteral("device_id")).toString();
    const int seq = object.value(QStringLiteral("seq")).toInt();
    return QStringLiteral("%1 %2 seq=%3").arg(type, device).arg(seq);
}

qint64 nowSec()
{
    return QDateTime::currentSecsSinceEpoch();
}

} // namespace Protocol
