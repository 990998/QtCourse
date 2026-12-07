#ifndef DATASERVICE_H
#define DATASERVICE_H

#include "core/scenemodel.h"

#include <QList>
#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVector>

struct TelemetryPoint
{
    qint64 timestamp = 0;
    double value = 0.0;
};

struct EventRecord
{
    int id = 0;
    QString deviceId;
    QString level;
    QString title;
    QString detail;
    qint64 timestamp = 0;
    bool acknowledged = false;
};

// SQLite 持久化：场景、场景动作、场景执行记录、命令任务。
class DataService : public QObject
{
    Q_OBJECT
public:
    explicit DataService(QObject *parent = nullptr);
    ~DataService() override;

    bool open(QString *error = nullptr);
    QString databasePath() const { return m_path; }

    QList<Scene> scenes() const;
    Scene scene(int sceneId) const;
    QList<SceneAction> actions(int sceneId) const;

    int createRun(int sceneId, const QString &sceneName);
    void finishRun(int runId, const QString &status, const QString &summary);

    void addCommandTask(int seq, int runId, const QString &deviceId,
                        const QString &command, const QJsonObject &params);
    void updateCommandTask(int seq, const QString &status, int retryCount,
                           const QString &error = QString());

    void addTelemetry(const QString &deviceId, const QString &metric, double value,
                      qint64 timestamp = 0);
    QVector<TelemetryPoint> telemetry(const QString &deviceId, const QString &metric,
                                      qint64 fromTimestamp) const;
    QStringList telemetryDevices() const;

    void addEvent(const QString &deviceId, const QString &level,
                  const QString &title, const QString &detail);
    QList<EventRecord> events(int limit = 200) const;
    void acknowledgeEvent(int eventId);

private:
    bool createTables(QString *error);
    bool seedScenes(QString *error);

    QSqlDatabase m_db;
    QString m_path;
};

#endif // DATASERVICE_H
