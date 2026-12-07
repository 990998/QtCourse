#ifndef DEVICESTATE_H
#define DEVICESTATE_H

#include <QJsonObject>
#include <QMetaType>
#include <QString>

// 一台设备的运行时信息。state 为设备最近一次上报的完整状态。
struct DeviceInfo
{
    QString id;
    QString name;
    QString type;          // light / curtain / ac / sensor
    QString room;
    QString fwVersion;
    QString address;
    bool online = false;
    qint64 lastSeen = 0;       // 秒级时间戳
    int heartbeatInterval = 5; // 秒
    QJsonObject state;

    QString typeName() const;
    QString stateText() const;
};

Q_DECLARE_METATYPE(DeviceInfo)

#endif // DEVICESTATE_H
