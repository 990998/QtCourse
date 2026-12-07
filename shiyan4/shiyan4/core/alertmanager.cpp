#include "alertmanager.h"

#include "data/dataservice.h"

AlertManager::AlertManager(DataService *data, QObject *parent)
    : QObject(parent)
    , m_data(data)
{
}

int AlertManager::activeCount() const
{
    int count = 0;
    for (auto it = m_active.constBegin(); it != m_active.constEnd(); ++it) {
        if (it.value())
            ++count;
    }
    return count;
}

void AlertManager::processTelemetry(const QString &deviceId, const QJsonObject &payload)
{
    if (payload.contains(QStringLiteral("temperature"))) {
        evaluate(deviceId, QStringLiteral("temperature"),
                 payload.value(QStringLiteral("temperature")).toDouble(),
                 30.0, 29.5, QStringLiteral("温度过高"), QStringLiteral("℃"));
    }
    if (payload.contains(QStringLiteral("humidity"))) {
        evaluate(deviceId, QStringLiteral("humidity"),
                 payload.value(QStringLiteral("humidity")).toDouble(),
                 75.0, 74.0, QStringLiteral("湿度过高"), QStringLiteral("%"));
    }
}

void AlertManager::evaluate(const QString &deviceId, const QString &metric, double value,
                            double threshold, double recover, const QString &title,
                            const QString &unit)
{
    const QString key = deviceId + QLatin1Char('/') + metric;
    const bool active = m_active.value(key, false);

    if (!active && value > threshold) {
        m_active.insert(key, true);
        const QString detail = QStringLiteral("%1：%2%3，阈值 %4%5")
                                   .arg(deviceId)
                                   .arg(value, 0, 'f', 1)
                                   .arg(unit)
                                   .arg(threshold, 0, 'f', 0)
                                   .arg(unit);
        m_data->addEvent(deviceId, QStringLiteral("warning"), title, detail);
        emit logMessage(QStringLiteral("[告警] %1 %2").arg(title, detail));
        emit alertChanged(activeCount(), QStringLiteral("%1：%2").arg(title, deviceId));
        return;
    }

    if (active && value < recover) {
        m_active.insert(key, false);
        const QString detail = QStringLiteral("%1：当前 %2%3，已低于恢复阈值 %4%5")
                                   .arg(deviceId)
                                   .arg(value, 0, 'f', 1)
                                   .arg(unit)
                                   .arg(recover, 0, 'f', 1)
                                   .arg(unit);
        m_data->addEvent(deviceId, QStringLiteral("info"),
                         title + QStringLiteral("已恢复"), detail);
        emit logMessage(QStringLiteral("[恢复] %1 %2").arg(title, detail));
        emit alertChanged(activeCount(), QStringLiteral("%1已恢复：%2").arg(title, deviceId));
    }
}
