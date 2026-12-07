#include "devicestate.h"

#include <QJsonDocument>

QString DeviceInfo::typeName() const
{
    if (type == QLatin1String("light"))
        return QStringLiteral("灯光");
    if (type == QLatin1String("curtain"))
        return QStringLiteral("窗帘");
    if (type == QLatin1String("ac"))
        return QStringLiteral("空调");
    if (type == QLatin1String("sensor"))
        return QStringLiteral("传感器");
    return type.isEmpty() ? QStringLiteral("未知") : type;
}

QString DeviceInfo::stateText() const
{
    if (type == QLatin1String("light")) {
        if (!state.value(QStringLiteral("power")).toBool(false))
            return QStringLiteral("关闭");
        const int brightness = state.value(QStringLiteral("brightness")).toInt(100);
        return QStringLiteral("开启 · 亮度 %1%").arg(brightness);
    }

    if (type == QLatin1String("curtain")) {
        const int position = state.value(QStringLiteral("position")).toInt(0);
        const QString motion = state.value(QStringLiteral("motion")).toString(QStringLiteral("idle"));
        if (motion == QLatin1String("opening"))
            return QStringLiteral("打开中 · %1%").arg(position);
        if (motion == QLatin1String("closing"))
            return QStringLiteral("关闭中 · %1%").arg(position);
        if (position <= 0)
            return QStringLiteral("已关闭");
        if (position >= 100)
            return QStringLiteral("已打开");
        return QStringLiteral("开度 %1%").arg(position);
    }

    if (type == QLatin1String("ac")) {
        if (!state.value(QStringLiteral("power")).toBool(false))
            return QStringLiteral("关闭");
        const QString mode = state.value(QStringLiteral("mode")).toString(QStringLiteral("cool"));
        QString modeText = QStringLiteral("制冷");
        if (mode == QLatin1String("heat"))
            modeText = QStringLiteral("制热");
        else if (mode == QLatin1String("fan"))
            modeText = QStringLiteral("送风");
        const int target = state.value(QStringLiteral("target_temp")).toInt(26);
        return QStringLiteral("%1 · %2℃").arg(modeText).arg(target);
    }

    if (type == QLatin1String("sensor")) {
        const double temperature = state.value(QStringLiteral("temperature")).toDouble();
        const double humidity = state.value(QStringLiteral("humidity")).toDouble();
        return QStringLiteral("%1℃ · %2%")
            .arg(temperature, 0, 'f', 1)
            .arg(humidity, 0, 'f', 0);
    }

    return QString::fromUtf8(QJsonDocument(state).toJson(QJsonDocument::Compact));
}
