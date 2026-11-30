#include "mainwindow.h"
#include "database.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QStyleFactory>
#include <QTimer>

namespace
{
int runSelfTest(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QString error;
    if (!Database::instance().open(&error)) {
        qCritical().noquote() << "OPEN_FAILED:" << error;
        return 1;
    }

    QString userId;
    QString fullName;
    const bool loginOk = Database::instance().login(QStringLiteral("admin"), QStringLiteral("123456"),
                                                    &userId, &fullName);
    const bool wrongPasswordOk = Database::instance().login(QStringLiteral("admin"),
                                                            QStringLiteral("wrong-password"));
    qInfo().noquote() << "LOGIN_OK:" << loginOk << fullName;
    qInfo() << "WRONG_PASSWORD_ACCEPTED:" << wrongPasswordOk;

    QSqlQuery countQuery(Database::instance().database());
    const bool countOk = countQuery.exec(QStringLiteral("SELECT COUNT(*) FROM Patient"))
                         && countQuery.next();
    const int patientCount = countOk ? countQuery.value(0).toInt() : -1;
    qInfo() << "PATIENT_COUNT:" << patientCount;

    if (!loginOk || wrongPasswordOk || !countOk) {
        Database::instance().close();
        return 2;
    }

    const QString testId = QStringLiteral("TEST") + Database::newId().left(12);
    QSqlQuery insertQuery(Database::instance().database());
    insertQuery.prepare(QStringLiteral("INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                                       "MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
                                       "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, datetime('now', 'localtime'))"));
    insertQuery.addBindValue(testId);
    insertQuery.addBindValue(QStringLiteral("TESTID0001"));
    insertQuery.addBindValue(QStringLiteral("自检患者"));
    insertQuery.addBindValue(1);
    insertQuery.addBindValue(QStringLiteral("2000-01-01"));
    insertQuery.addBindValue(170.0);
    insertQuery.addBindValue(60.0);
    insertQuery.addBindValue(QStringLiteral("13900000000"));
    insertQuery.addBindValue(26);
    const bool insertOk = insertQuery.exec();

    QSqlQuery verifyQuery(Database::instance().database());
    verifyQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
    verifyQuery.addBindValue(testId);
    const bool found = verifyQuery.exec() && verifyQuery.next() && verifyQuery.value(0).toInt() == 1;

    QSqlQuery deleteQuery(Database::instance().database());
    deleteQuery.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    deleteQuery.addBindValue(testId);
    const bool deleteOk = deleteQuery.exec();

    qInfo() << "INSERT_OK:" << insertOk << "VERIFY_FOUND:" << found << "DELETE_OK:" << deleteOk;

    Database::instance().close();
    return (insertOk && found && deleteOk) ? 0 : 3;
}

void applyStyleSheet()
{
    qApp->setStyleSheet(QString::fromUtf8(R"QSS(
QWidget {
    font-family: "Microsoft YaHei", "PingFang SC", "Noto Sans CJK SC", sans-serif;
    font-size: 26px;
}
QMainWindow, QWidget#page {
    background-color: #f5f7fa;
}
QFrame#loginCard {
    background-color: #ffffff;
    border: 1px solid #e4e7ed;
    border-radius: 12px;
}
QLabel#loginTitle {
    font-size: 48px;
    font-weight: 600;
    color: #1f2d3d;
}
QLabel#subTitle {
    color: #909399;
    font-size: 26px;
}
QLabel#hintLabel {
    color: #909399;
    font-size: 24px;
}
QLabel#errorLabel {
    color: #f56c6c;
    font-size: 24px;
}
QLabel#pageTitle {
    font-size: 40px;
    font-weight: 600;
    color: #1f2d3d;
}
QLabel#toolbarStudent {
    color: #606266;
    padding: 0 8px;
}
QLabel#toolbarUser {
    color: #409eff;
    padding: 0 8px;
    font-weight: 600;
}
QPushButton {
    padding: 6px 16px;
    border: 1px solid #dcdfe6;
    border-radius: 4px;
    background-color: #ffffff;
    color: #303133;
}
QPushButton:hover {
    color: #409eff;
    border-color: #c6e2ff;
    background-color: #ecf5ff;
}
QPushButton:pressed {
    color: #337ecc;
    border-color: #409eff;
}
QPushButton:disabled {
    color: #c0c4cc;
    background-color: #f5f7fa;
}
QPushButton#primaryButton {
    background-color: #409eff;
    border-color: #409eff;
    color: #ffffff;
}
QPushButton#primaryButton:hover {
    background-color: #66b1ff;
    border-color: #66b1ff;
    color: #ffffff;
}
QPushButton#dangerButton:hover {
    color: #f56c6c;
    border-color: #fbc4c4;
    background-color: #fef0f0;
}
QPushButton#linkButton {
    border: none;
    background-color: transparent;
    color: #409eff;
    padding: 4px 6px;
}
QPushButton#linkButton:hover {
    background-color: transparent;
    text-decoration: underline;
}
QPushButton#moduleButton {
    min-width: 260px;
    min-height: 170px;
    font-size: 34px;
    font-weight: 600;
    border-radius: 8px;
}
QPushButton#moduleButton:hover {
    border-color: #409eff;
    color: #409eff;
    background-color: #ecf5ff;
}
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox {
    padding: 5px 8px;
    border: 1px solid #dcdfe6;
    border-radius: 4px;
    background-color: #ffffff;
    min-height: 20px;
}
QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus {
    border-color: #409eff;
}
QLineEdit:read-only, QLineEdit:disabled {
    background-color: #f5f7fa;
    color: #909399;
}
QTableView {
    background-color: #ffffff;
    alternate-background-color: #fafafa;
    border: 1px solid #ebeef5;
    border-radius: 4px;
    selection-background-color: #d9ecff;
    selection-color: #1f2d3d;
    gridline-color: #ebeef5;
}
QHeaderView::section {
    background-color: #f5f7fa;
    color: #606266;
    padding: 7px;
    border: none;
    border-bottom: 1px solid #ebeef5;
    font-weight: 600;
}
QToolBar#mainToolBar {
    background-color: #ffffff;
    border-bottom: 1px solid #e4e7ed;
    spacing: 14px;
    padding: 4px 36px;
}
QToolBar#mainToolBar QToolButton {
    padding: 6px 14px;
    border: 1px solid transparent;
    border-radius: 4px;
    color: #303133;
}
QToolBar#mainToolBar QToolButton:hover {
    color: #409eff;
    background-color: #ecf5ff;
    border-color: #c6e2ff;
}
QDialog {
    background-color: #f5f7fa;
}
)QSS"));
}
}

int main(int argc, char *argv[])
{
    bool selfTest = false;
    bool smokeTest = false;
    for (int i = 1; i < argc; ++i) {
        const QString argument = QString::fromLocal8Bit(argv[i]);
        if (argument == QStringLiteral("--selftest"))
            selfTest = true;
        else if (argument == QStringLiteral("--smoke"))
            smokeTest = true;
    }

    if (selfTest)
        return runSelfTest(argc, argv);

    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HospitalSystem"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    applyStyleSheet();

    MainWindow window;
    window.show();

    if (smokeTest)
        QTimer::singleShot(1500, &app, &QCoreApplication::quit);

    return app.exec();
}
