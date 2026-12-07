#ifndef ALERTMANAGER_H
#define ALERTMANAGER_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>

class DataService;

// 阈值告警：温湿度越过阈值时写入事件，恢复时再写一条恢复事件。
class AlertManager : public QObject
{
    Q_OBJECT
public:
    explicit AlertManager(DataService *data, QObject *parent = nullptr);

    int activeCount() const;

public slots:
    void processTelemetry(const QString &deviceId, const QJsonObject &payload);

signals:
    void alertChanged(int activeCount, const QString &latest);
    void logMessage(const QString &text);

private:
    void evaluate(const QString &deviceId, const QString &metric, double value,
                  double threshold, double recover, const QString &title,
                  const QString &unit);

    DataService *m_data;
    QHash<QString, bool> m_active; // key: deviceId/metric
};

#endif // ALERTMANAGER_H
