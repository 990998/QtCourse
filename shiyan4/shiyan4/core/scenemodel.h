#ifndef SCENEMODEL_H
#define SCENEMODEL_H

#include <QJsonObject>
#include <QString>

// 场景里的一个动作：对某台设备下发一条命令。
struct SceneAction
{
    int id = 0;
    int sceneId = 0;
    QString deviceId;
    QString command;
    QJsonObject params;
    int delayMs = 0;
    int sort = 0;
};

struct Scene
{
    int id = 0;
    QString name;
    QString icon;
    int actionCount = 0;
};

inline QString sceneCommandText(const QString &command)
{
    if (command == QLatin1String("set_power"))
        return QStringLiteral("开关");
    if (command == QLatin1String("set_brightness"))
        return QStringLiteral("亮度");
    if (command == QLatin1String("set_position"))
        return QStringLiteral("开度");
    if (command == QLatin1String("set_ac"))
        return QStringLiteral("空调设置");
    return command;
}

#endif // SCENEMODEL_H
