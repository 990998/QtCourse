#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

class Database
{
public:
    static Database &instance();

    bool open(QString *errorMessage = nullptr);
    void close();
    bool isOpen() const;

    bool login(const QString &username, const QString &password,
               QString *userId = nullptr, QString *fullName = nullptr);
    bool registerUser(const QString &fullName, const QString &username,
                      const QString &password, QString *errorMessage = nullptr);
    bool logEvent(const QString &userId, const QString &event);

    QSqlDatabase database() const;
    QString lastError() const;

    static QString newId();

private:
    Database();
    ~Database();
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    bool createTables(QString *errorMessage);
    bool seedData(QString *errorMessage);

    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // DATABASE_H
