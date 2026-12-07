#include "dataservice.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QJsonDocument>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

const char *kConnectionName = "smarthome";

qint64 nowSec()
{
    return QDateTime::currentSecsSinceEpoch();
}

QString toJsonText(const QJsonObject &object)
{
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}

QJsonObject fromJsonText(const QString &text)
{
    return QJsonDocument::fromJson(text.toUtf8()).object();
}

} // namespace

DataService::DataService(QObject *parent)
    : QObject(parent)
{
}

DataService::~DataService()
{
    if (m_db.isOpen())
        m_db.close();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(QString::fromLatin1(kConnectionName));
}

bool DataService::open(QString *error)
{
    m_path = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("smarthome.db"));

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                     QString::fromLatin1(kConnectionName));
    m_db.setDatabaseName(m_path);

    if (!m_db.open()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }

    if (!createTables(error))
        return false;
    if (!seedScenes(error))
        return false;

    return true;
}

bool DataService::createTables(QString *error)
{
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS scene ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " name TEXT NOT NULL,"
            " icon TEXT,"
            " sort INTEGER DEFAULT 0)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS scene_action ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " scene_id INTEGER NOT NULL,"
            " device_id TEXT NOT NULL,"
            " command TEXT NOT NULL,"
            " params_json TEXT,"
            " delay_ms INTEGER DEFAULT 0,"
            " sort INTEGER DEFAULT 0)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS scene_run ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " scene_id INTEGER,"
            " scene_name TEXT,"
            " started_at INTEGER,"
            " finished_at INTEGER,"
            " status TEXT,"
            " summary TEXT)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS command_task ("
            " seq INTEGER PRIMARY KEY,"
            " run_id INTEGER,"
            " device_id TEXT,"
            " command TEXT,"
            " params_json TEXT,"
            " status TEXT,"
            " retry_count INTEGER DEFAULT 0,"
            " sent_at INTEGER,"
            " ack_at INTEGER,"
            " error TEXT)")
    };

    QSqlQuery query(m_db);
    for (const QString &sql : statements) {
        if (!query.exec(sql)) {
            if (error)
                *error = query.lastError().text();
            return false;
        }
    }
    return true;
}

bool DataService::seedScenes(QString *error)
{
    QSqlQuery countQuery(m_db);
    if (!countQuery.exec(QStringLiteral("SELECT COUNT(*) FROM scene")) || !countQuery.next()) {
        if (error)
            *error = countQuery.lastError().text();
        return false;
    }
    if (countQuery.value(0).toInt() > 0)
        return true;

    struct SeedAction {
        QString device;
        QString command;
        QString params;
        int delayMs;
    };
    struct SeedScene {
        QString name;
        QString icon;
        QList<SeedAction> actions;
    };

    const QList<SeedScene> seeds = {
        {QStringLiteral("回家"), QStringLiteral("home"),
         {{QStringLiteral("light-01"), QStringLiteral("set_power"), QStringLiteral("{\"on\":true}"), 0},
          {QStringLiteral("curtain-01"), QStringLiteral("set_position"), QStringLiteral("{\"position\":100}"), 400},
          {QStringLiteral("ac-01"), QStringLiteral("set_ac"), QStringLiteral("{\"on\":true,\"mode\":\"cool\",\"target_temp\":26}"), 400}}},
        {QStringLiteral("离家"), QStringLiteral("away"),
         {{QStringLiteral("light-01"), QStringLiteral("set_power"), QStringLiteral("{\"on\":false}"), 0},
          {QStringLiteral("light-02"), QStringLiteral("set_power"), QStringLiteral("{\"on\":false}"), 200},
          {QStringLiteral("ac-01"), QStringLiteral("set_power"), QStringLiteral("{\"on\":false}"), 200},
          {QStringLiteral("curtain-01"), QStringLiteral("set_position"), QStringLiteral("{\"position\":0}"), 400}}},
        {QStringLiteral("睡眠"), QStringLiteral("sleep"),
         {{QStringLiteral("light-01"), QStringLiteral("set_power"), QStringLiteral("{\"on\":false}"), 0},
          {QStringLiteral("light-02"), QStringLiteral("set_power"), QStringLiteral("{\"on\":true}"), 300},
          {QStringLiteral("light-02"), QStringLiteral("set_brightness"), QStringLiteral("{\"value\":10}"), 600},
          {QStringLiteral("ac-01"), QStringLiteral("set_ac"), QStringLiteral("{\"on\":true,\"mode\":\"cool\",\"target_temp\":27,\"fan\":\"low\"}"), 400}}},
    };

    if (!m_db.transaction()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }

    for (int i = 0; i < seeds.size(); ++i) {
        const SeedScene &scene = seeds.at(i);
        QSqlQuery sceneQuery(m_db);
        sceneQuery.prepare(QStringLiteral(
            "INSERT INTO scene(name, icon, sort) VALUES(?, ?, ?)"));
        sceneQuery.addBindValue(scene.name);
        sceneQuery.addBindValue(scene.icon);
        sceneQuery.addBindValue(i);
        if (!sceneQuery.exec()) {
            m_db.rollback();
            if (error)
                *error = sceneQuery.lastError().text();
            return false;
        }

        const int sceneId = sceneQuery.lastInsertId().toInt();
        for (int j = 0; j < scene.actions.size(); ++j) {
            const SeedAction &action = scene.actions.at(j);
            QSqlQuery actionQuery(m_db);
            actionQuery.prepare(QStringLiteral(
                "INSERT INTO scene_action(scene_id, device_id, command, params_json, delay_ms, sort)"
                " VALUES(?, ?, ?, ?, ?, ?)"));
            actionQuery.addBindValue(sceneId);
            actionQuery.addBindValue(action.device);
            actionQuery.addBindValue(action.command);
            actionQuery.addBindValue(action.params);
            actionQuery.addBindValue(action.delayMs);
            actionQuery.addBindValue(j);
            if (!actionQuery.exec()) {
                m_db.rollback();
                if (error)
                    *error = actionQuery.lastError().text();
                return false;
            }
        }
    }

    if (!m_db.commit()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }
    return true;
}

QList<Scene> DataService::scenes() const
{
    QList<Scene> result;
    QSqlQuery query(m_db);
    const QString sql = QStringLiteral(
        "SELECT s.id, s.name, s.icon, COUNT(a.id)"
        " FROM scene s LEFT JOIN scene_action a ON a.scene_id = s.id"
        " GROUP BY s.id ORDER BY s.sort, s.id");
    if (!query.exec(sql))
        return result;

    while (query.next()) {
        Scene scene;
        scene.id = query.value(0).toInt();
        scene.name = query.value(1).toString();
        scene.icon = query.value(2).toString();
        scene.actionCount = query.value(3).toInt();
        result.append(scene);
    }
    return result;
}

Scene DataService::scene(int sceneId) const
{
    Scene scene;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT id, name, icon FROM scene WHERE id = ?"));
    query.addBindValue(sceneId);
    if (query.exec() && query.next()) {
        scene.id = query.value(0).toInt();
        scene.name = query.value(1).toString();
        scene.icon = query.value(2).toString();
    }
    return scene;
}

QList<SceneAction> DataService::actions(int sceneId) const
{
    QList<SceneAction> result;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT id, scene_id, device_id, command, params_json, delay_ms, sort"
        " FROM scene_action WHERE scene_id = ? ORDER BY sort, id"));
    query.addBindValue(sceneId);
    if (!query.exec())
        return result;

    while (query.next()) {
        SceneAction action;
        action.id = query.value(0).toInt();
        action.sceneId = query.value(1).toInt();
        action.deviceId = query.value(2).toString();
        action.command = query.value(3).toString();
        action.params = fromJsonText(query.value(4).toString());
        action.delayMs = query.value(5).toInt();
        action.sort = query.value(6).toInt();
        result.append(action);
    }
    return result;
}

int DataService::createRun(int sceneId, const QString &sceneName)
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO scene_run(scene_id, scene_name, started_at, status)"
        " VALUES(?, ?, ?, ?)"));
    query.addBindValue(sceneId);
    query.addBindValue(sceneName);
    query.addBindValue(nowSec());
    query.addBindValue(QStringLiteral("running"));
    if (!query.exec())
        return 0;
    return query.lastInsertId().toInt();
}

void DataService::finishRun(int runId, const QString &status, const QString &summary)
{
    if (runId <= 0)
        return;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "UPDATE scene_run SET finished_at = ?, status = ?, summary = ? WHERE id = ?"));
    query.addBindValue(nowSec());
    query.addBindValue(status);
    query.addBindValue(summary);
    query.addBindValue(runId);
    query.exec();
}

void DataService::addCommandTask(int seq, int runId, const QString &deviceId,
                                 const QString &command, const QJsonObject &params)
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO command_task"
        "(seq, run_id, device_id, command, params_json, status, retry_count, sent_at)"
        " VALUES(?, ?, ?, ?, ?, ?, 0, ?)"));
    query.addBindValue(seq);
    query.addBindValue(runId);
    query.addBindValue(deviceId);
    query.addBindValue(command);
    query.addBindValue(toJsonText(params));
    query.addBindValue(QStringLiteral("sent"));
    query.addBindValue(nowSec());
    query.exec();
}

void DataService::updateCommandTask(int seq, const QString &status, int retryCount,
                                    const QString &error)
{
    if (seq <= 0)
        return;
    QSqlQuery query(m_db);
    if (status == QLatin1String("acked") || status == QLatin1String("success")) {
        query.prepare(QStringLiteral(
            "UPDATE command_task SET status = ?, retry_count = ?, ack_at = ?, error = ?"
            " WHERE seq = ?"));
        query.addBindValue(status);
        query.addBindValue(retryCount);
        query.addBindValue(nowSec());
        query.addBindValue(error);
        query.addBindValue(seq);
    } else {
        query.prepare(QStringLiteral(
            "UPDATE command_task SET status = ?, retry_count = ?, error = ? WHERE seq = ?"));
        query.addBindValue(status);
        query.addBindValue(retryCount);
        query.addBindValue(error);
        query.addBindValue(seq);
    }
    query.exec();
}
