#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "core/devicestate.h"

#include <QHash>
#include <QMainWindow>

class QGridLayout;
class QLabel;
class QPlainTextEdit;
class QTabWidget;
class QTableView;
class QTimer;
class QWidget;

class DeviceCard;
class DeviceManager;
class DeviceTableModel;
class DataService;
class AlertManager;
class HistoryPage;
class SceneRunner;
class TcpServer;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onDeviceAdded(const DeviceInfo &info);
    void onDeviceUpdated(const DeviceInfo &info);
    void onStatsChanged(int online, int total);
    void onActionRequested(const QString &deviceId);
    void onTelemetry(const QString &deviceId, const QJsonObject &payload);
    void onAlertsChanged(int activeCount, const QString &latest);
    void appendLog(const QString &text);

private:
    void buildUi();
    QWidget *createLogPage();

    TcpServer *m_server;
    DeviceManager *m_manager;
    DataService *m_data;
    SceneRunner *m_sceneRunner;
    AlertManager *m_alertManager;
    DeviceTableModel *m_model;
    HistoryPage *m_historyPage;
    QLabel *m_alertBanner;

    QTabWidget *m_tabs;
    QWidget *m_dashboard;
    QGridLayout *m_cardLayout;
    QHash<QString, DeviceCard *> m_cards;

    QTableView *m_table;
    QPlainTextEdit *m_log;
    QLabel *m_statusLabel;
    QTimer *m_clockTimer;
};

#endif // MAINWINDOW_H
