#include "database.h"
#include "dbconfig.h"

#include <QDate>
#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QUuid>
#include <QVariant>
#include <QVariantList>

namespace
{
const char *kConnectionName = "hospital_connection";

QString nowText()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

int calculateAge(const QString &dob)
{
    const QDate birthDate = QDate::fromString(dob, QStringLiteral("yyyy-MM-dd"));
    if (!birthDate.isValid())
        return 0;

    const QDate today = QDate::currentDate();
    int age = today.year() - birthDate.year();
    if (today.month() < birthDate.month()
        || (today.month() == birthDate.month() && today.day() < birthDate.day())) {
        --age;
    }
    return qMax(0, age);
}

bool executeInsert(QSqlDatabase db, const QString &sql, const QVariantList &values, QString *error)
{
    QSqlQuery query(db);
    if (!query.prepare(sql)) {
        if (error)
            *error = query.lastError().text();
        return false;
    }

    for (const QVariant &value : values)
        query.addBindValue(value);

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}
}

Database &Database::instance()
{
    static Database instance;
    return instance;
}

Database::Database()
{
}

Database::~Database()
{
    close();
}

QString Database::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).remove(QLatin1Char('-'));
}

bool Database::open(QString *errorMessage)
{
    if (m_db.isOpen())
        return true;

    if (QSqlDatabase::contains(QLatin1String(kConnectionName))) {
        m_db = QSqlDatabase::database(QLatin1String(kConnectionName));
    } else {
        m_db = QSqlDatabase::addDatabase(QStringLiteral("QMYSQL"), QLatin1String(kConnectionName));
        m_db.setHostName(DbConfig::host());
        m_db.setPort(DbConfig::port());
        m_db.setUserName(DbConfig::user());
        m_db.setPassword(DbConfig::password());
        m_db.setConnectOptions(QStringLiteral("MYSQL_OPT_CONNECT_TIMEOUT=5"));
    }

    // 第一步：不指定数据库名，先连接 MySQL 服务器并确保数据库存在
    m_db.setDatabaseName(QString());
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        if (errorMessage) {
            *errorMessage = QStringLiteral("连接 MySQL 服务器失败（%1:%2，用户 %3）：%4")
                                    .arg(DbConfig::host())
                                    .arg(DbConfig::port())
                                    .arg(DbConfig::user(), m_lastError);
        }
        return false;
    }

    QSqlQuery createDatabaseQuery(m_db);
    const QString createDatabaseSql =
            QStringLiteral("CREATE DATABASE IF NOT EXISTS `%1` "
                           "DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci")
                    .arg(DbConfig::database());
    if (!createDatabaseQuery.exec(createDatabaseSql)) {
        m_lastError = createDatabaseQuery.lastError().text();
        if (errorMessage)
            *errorMessage = QStringLiteral("创建数据库 %1 失败：%2").arg(DbConfig::database(), m_lastError);
        m_db.close();
        return false;
    }
    m_db.close();

    // 第二步：连接到 hospital 数据库
    m_db.setDatabaseName(DbConfig::database());
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        if (errorMessage)
            *errorMessage = QStringLiteral("打开数据库 %1 失败：%2").arg(DbConfig::database(), m_lastError);
        m_db.close();
        return false;
    }

    if (!createTables(errorMessage)) {
        close();
        return false;
    }

    if (!seedData(errorMessage)) {
        close();
        return false;
    }

    return true;
}

void Database::close()
{
    if (m_db.isOpen())
        m_db.close();

    m_db = QSqlDatabase();

    if (QSqlDatabase::contains(QLatin1String(kConnectionName)))
        QSqlDatabase::removeDatabase(QLatin1String(kConnectionName));
}

bool Database::isOpen() const
{
    return m_db.isOpen();
}

bool Database::createTables(QString *errorMessage)
{
    const QStringList statements = {
        QStringLiteral("CREATE TABLE IF NOT EXISTS `User` ("
                       "`ID` CHAR(32) NOT NULL,"
                       "`FULLNAME` VARCHAR(50) NOT NULL,"
                       "`USERNAME` VARCHAR(50) NOT NULL,"
                       "`PASSWORD` VARCHAR(64) NOT NULL,"
                       "PRIMARY KEY (`ID`),"
                       "UNIQUE KEY `uk_user_username` (`USERNAME`)"
                       ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS `Patient` ("
                       "`ID` CHAR(32) NOT NULL,"
                       "`ID_CARD` VARCHAR(20) DEFAULT NULL,"
                       "`NAME` VARCHAR(50) NOT NULL,"
                       "`SEX` TINYINT DEFAULT 0,"
                       "`DOB` VARCHAR(10) DEFAULT NULL,"
                       "`HEIGHT` DECIMAL(5,1) DEFAULT 0.0,"
                       "`WEIGHT` DECIMAL(5,1) DEFAULT 0.0,"
                       "`MOBILEPHONE` VARCHAR(20) DEFAULT NULL,"
                       "`AGE` INT DEFAULT 0,"
                       "`CREATEDTIMESTAMP` VARCHAR(19) DEFAULT NULL,"
                       "PRIMARY KEY (`ID`)"
                       ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS `Department` ("
                       "`ID` CHAR(32) NOT NULL,"
                       "`NAME` VARCHAR(50) NOT NULL,"
                       "PRIMARY KEY (`ID`)"
                       ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS `Doctor` ("
                       "`ID` CHAR(32) NOT NULL,"
                       "`EMPLOYEENO` VARCHAR(20) DEFAULT NULL,"
                       "`NAME` VARCHAR(50) NOT NULL,"
                       "`DEPARTMENT_ID` CHAR(32) DEFAULT NULL,"
                       "PRIMARY KEY (`ID`),"
                       "CONSTRAINT `fk_doctor_department` FOREIGN KEY (`DEPARTMENT_ID`) "
                       "REFERENCES `Department` (`ID`) ON DELETE SET NULL ON UPDATE CASCADE"
                       ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS `History` ("
                       "`ID` CHAR(32) NOT NULL,"
                       "`USER_ID` CHAR(32) DEFAULT NULL,"
                       "`EVENT` VARCHAR(200) DEFAULT NULL,"
                       "`TIMESTAMP` VARCHAR(19) DEFAULT NULL,"
                       "PRIMARY KEY (`ID`),"
                       "CONSTRAINT `fk_history_user` FOREIGN KEY (`USER_ID`) "
                       "REFERENCES `User` (`ID`) ON DELETE SET NULL ON UPDATE CASCADE"
                       ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4")
    };

    for (const QString &statement : statements) {
        QSqlQuery query(m_db);
        if (!query.exec(statement)) {
            m_lastError = query.lastError().text();
            if (errorMessage)
                *errorMessage = QStringLiteral("创建数据表失败：%1").arg(m_lastError);
            return false;
        }
    }
    return true;
}

bool Database::seedData(QString *errorMessage)
{
    QSqlQuery countQuery(m_db);
    if (countQuery.exec(QStringLiteral("SELECT COUNT(*) FROM `User`"))
        && countQuery.next() && countQuery.value(0).toInt() > 0) {
        return true;
    }

    if (!m_db.transaction()) {
        m_lastError = m_db.lastError().text();
        if (errorMessage)
            *errorMessage = QStringLiteral("启动数据库事务失败：%1").arg(m_lastError);
        return false;
    }

    bool ok = true;
    QString insertError;

    ok = executeInsert(m_db,
                       QStringLiteral("INSERT INTO `User`(ID, FULLNAME, USERNAME, PASSWORD) VALUES(?, ?, ?, ?)"),
                       {newId(), QStringLiteral("系统管理员"), QStringLiteral("admin"), QStringLiteral("123456")},
                       &insertError);

    if (ok) {
        ok = executeInsert(m_db, QStringLiteral("INSERT INTO Department(ID, NAME) VALUES(?, ?)"),
                           {QStringLiteral("D001"), QStringLiteral("内科")}, &insertError);
    }
    if (ok) {
        ok = executeInsert(m_db, QStringLiteral("INSERT INTO Department(ID, NAME) VALUES(?, ?)"),
                           {QStringLiteral("D002"), QStringLiteral("外科")}, &insertError);
    }
    if (ok) {
        ok = executeInsert(m_db, QStringLiteral("INSERT INTO Department(ID, NAME) VALUES(?, ?)"),
                           {QStringLiteral("D003"), QStringLiteral("儿科")}, &insertError);
    }
    if (ok) {
        ok = executeInsert(m_db,
                           QStringLiteral("INSERT INTO Doctor(ID, EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES(?, ?, ?, ?)"),
                           {QStringLiteral("DOC001"), QStringLiteral("E1001"),
                            QStringLiteral("张医生"), QStringLiteral("D001")},
                           &insertError);
    }
    if (ok) {
        ok = executeInsert(m_db,
                           QStringLiteral("INSERT INTO Doctor(ID, EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES(?, ?, ?, ?)"),
                           {QStringLiteral("DOC002"), QStringLiteral("E1002"),
                            QStringLiteral("李医生"), QStringLiteral("D002")},
                           &insertError);
    }

    const struct PatientSeed {
        const char *id;
        const char *idCard;
        const char *name;
        int sex;
        const char *dob;
        double height;
        double weight;
        const char *mobile;
    } patients[] = {
        {"P001", "441900199001011234", "张三", 1, "1990-01-01", 175.0, 68.0, "13800000001"},
        {"P002", "441900199205052345", "李四", 0, "1992-05-05", 162.0, 52.5, "13800000002"},
        {"P003", "441900198811113456", "王五", 1, "1988-11-11", 180.0, 75.0, "13800000003"}
    };

    for (const PatientSeed &patient : patients) {
        if (!ok)
            break;
        ok = executeInsert(m_db,
                           QStringLiteral("INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                                          "MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
                                          "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"),
                           {QString::fromLatin1(patient.id), QString::fromLatin1(patient.idCard),
                            QString::fromUtf8(patient.name), patient.sex,
                            QString::fromLatin1(patient.dob), patient.height, patient.weight,
                            QString::fromLatin1(patient.mobile), calculateAge(QString::fromLatin1(patient.dob)),
                            nowText()},
                           &insertError);
    }

    if (!ok) {
        m_db.rollback();
        m_lastError = insertError;
        if (errorMessage)
            *errorMessage = QStringLiteral("初始化示例数据失败：%1").arg(insertError);
        return false;
    }

    if (!m_db.commit()) {
        m_lastError = m_db.lastError().text();
        if (errorMessage)
            *errorMessage = QStringLiteral("提交初始化数据失败：%1").arg(m_lastError);
        return false;
    }

    return true;
}

bool Database::login(const QString &username, const QString &password,
                     QString *userId, QString *fullName)
{
    if (!m_db.isOpen())
        return false;

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT ID, FULLNAME FROM `User` WHERE USERNAME = ? AND PASSWORD = ?"));
    query.addBindValue(username.trimmed());
    query.addBindValue(password);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    if (!query.next())
        return false;

    if (userId)
        *userId = query.value(0).toString();
    if (fullName)
        *fullName = query.value(1).toString();
    return true;
}

bool Database::registerUser(const QString &fullName, const QString &username,
                            const QString &password, QString *errorMessage)
{
    const QString trimmedName = fullName.trimmed();
    const QString trimmedUsername = username.trimmed();

    if (trimmedName.isEmpty() || trimmedUsername.isEmpty() || password.isEmpty()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("姓名、用户名和密码均不能为空。");
        return false;
    }

    if (trimmedUsername.contains(QLatin1Char(' '))) {
        if (errorMessage)
            *errorMessage = QStringLiteral("用户名不能包含空格。");
        return false;
    }

    QSqlQuery checkQuery(m_db);
    checkQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM `User` WHERE USERNAME = ?"));
    checkQuery.addBindValue(trimmedUsername);
    if (!checkQuery.exec() || !checkQuery.next()) {
        m_lastError = checkQuery.lastError().text();
        if (errorMessage)
            *errorMessage = QStringLiteral("检查用户名失败：%1").arg(m_lastError);
        return false;
    }
    if (checkQuery.value(0).toInt() > 0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("用户名“%1”已被注册，请更换。").arg(trimmedUsername);
        return false;
    }

    QSqlQuery insertQuery(m_db);
    insertQuery.prepare(QStringLiteral("INSERT INTO `User`(ID, FULLNAME, USERNAME, PASSWORD) VALUES(?, ?, ?, ?)"));
    insertQuery.addBindValue(newId());
    insertQuery.addBindValue(trimmedName);
    insertQuery.addBindValue(trimmedUsername);
    insertQuery.addBindValue(password);

    if (!insertQuery.exec()) {
        m_lastError = insertQuery.lastError().text();
        if (errorMessage)
            *errorMessage = QStringLiteral("注册失败：%1").arg(m_lastError);
        return false;
    }
    return true;
}

bool Database::logEvent(const QString &userId, const QString &event)
{
    if (!m_db.isOpen() || userId.isEmpty() || event.isEmpty())
        return false;

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("INSERT INTO `History`(ID, USER_ID, EVENT, `TIMESTAMP`) VALUES(?, ?, ?, ?)"));
    query.addBindValue(newId());
    query.addBindValue(userId);
    query.addBindValue(event);
    query.addBindValue(nowText());

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return true;
}

QSqlDatabase Database::database() const
{
    return m_db;
}

QString Database::lastError() const
{
    return m_lastError;
}
