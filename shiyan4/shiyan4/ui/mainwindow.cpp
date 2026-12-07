#include "mainwindow.h"

#include "core/devicemanager.h"
#include "model/devicetablemodel.h"
#include "net/tcpserver.h"
#include "ui/devicecard.h"

#include <QDateTime>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_server(new TcpServer(this))
    , m_manager(new DeviceManager(this))
    , m_model(new DeviceTableModel(this))
    , m_tabs(nullptr)
    , m_dashboard(nullptr)
    , m_cardLayout(nullptr)
    , m_table(nullptr)
    , m_log(nullptr)
    , m_statusLabel(nullptr)
    , m_clockTimer(new QTimer(this))
{
    setWindowTitle(QStringLiteral("智能家居控制台 - SmartHome"));
    resize(1180, 760);

    m_manager->attachServer(m_server);
    connect(m_manager, &DeviceManager::deviceAdded, this, &MainWindow::onDeviceAdded);
    connect(m_manager, &DeviceManager::deviceUpdated, this, &MainWindow::onDeviceUpdated);
    connect(m_manager, &DeviceManager::statsChanged, this, &MainWindow::onStatsChanged);
    connect(m_manager, &DeviceManager::logMessage, this, &MainWindow::appendLog);

    buildUi();

    connect(m_clockTimer, &QTimer::timeout, this, [this] {
        m_model->touchTimes();
    });
    m_clockTimer->start(5000);

    QString error;
    if (!m_server->start(9000, &error)) {
        appendLog(QStringLiteral("[启动失败] %1").arg(error));
        m_statusLabel->setText(QStringLiteral("监听失败：%1").arg(error));
        QMessageBox::warning(this, QStringLiteral("端口监听失败"),
                             QStringLiteral("无法监听 9000 端口：%1\n请检查端口是否被占用。")
                                 .arg(error));
    } else {
        m_statusLabel->setText(QStringLiteral("监听端口 9000 · 在线 0/0"));
    }
}

void MainWindow::buildUi()
{
    m_tabs = new QTabWidget(this);
    setCentralWidget(m_tabs);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    m_dashboard = new QWidget(scroll);
    m_cardLayout = new QGridLayout(m_dashboard);
    m_cardLayout->setContentsMargins(18, 18, 18, 18);
    m_cardLayout->setSpacing(12);
    m_cardLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    scroll->setWidget(m_dashboard);
    m_tabs->addTab(scroll, QStringLiteral("设备看板"));

    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(DeviceTableModel::IdColumn,
                                                     QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(DeviceTableModel::StatusColumn,
                                                     QHeaderView::ResizeToContents);
    m_tabs->addTab(m_table, QStringLiteral("设备列表"));

    m_tabs->addTab(createLogPage(), QStringLiteral("通信日志"));

    m_statusLabel = new QLabel(QStringLiteral("未启动"), this);
    statusBar()->addPermanentWidget(m_statusLabel);
    statusBar()->showMessage(QStringLiteral(
        "提示：先启动 DeviceSimulator，再启动本程序；设备会自动重连。"));
}

QWidget *MainWindow::createLogPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);

    auto *bar = new QHBoxLayout;
    bar->addStretch(1);
    auto *clearButton = new QPushButton(QStringLiteral("清空日志"), page);
    bar->addWidget(clearButton);
    layout->addLayout(bar);

    m_log = new QPlainTextEdit(page);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(3000);
    layout->addWidget(m_log, 1);

    connect(clearButton, &QPushButton::clicked, m_log, &QPlainTextEdit::clear);
    return page;
}

void MainWindow::onDeviceAdded(const DeviceInfo &info)
{
    auto *card = new DeviceCard(m_dashboard);
    connect(card, &DeviceCard::actionRequested, this, &MainWindow::onActionRequested);

    const int index = m_cards.size();
    m_cardLayout->addWidget(card, index / 3, index % 3);
    m_cards.insert(info.id, card);
    card->setDevice(info);

    m_model->upsert(info);
}

void MainWindow::onDeviceUpdated(const DeviceInfo &info)
{
    m_model->upsert(info);
    if (DeviceCard *card = m_cards.value(info.id, nullptr))
        card->setDevice(info);
}

void MainWindow::onStatsChanged(int online, int total)
{
    if (!m_statusLabel)
        return;
    m_statusLabel->setText(QStringLiteral("监听端口 %1 · 在线 %2/%3")
                               .arg(m_server->port())
                               .arg(online)
                               .arg(total));
}

void MainWindow::onActionRequested(const QString &deviceId)
{
    const DeviceInfo info = m_manager->device(deviceId);
    if (info.id.isEmpty())
        return;

    if (info.type == QLatin1String("light") || info.type == QLatin1String("ac")) {
        const bool on = !info.state.value(QStringLiteral("power")).toBool(false);
        QJsonObject params;
        params.insert(QStringLiteral("on"), on);
        m_manager->sendCommand(deviceId, QStringLiteral("set_power"), params);
    } else if (info.type == QLatin1String("curtain")) {
        const int position = info.state.value(QStringLiteral("position")).toInt(0);
        QJsonObject params;
        params.insert(QStringLiteral("position"), position >= 50 ? 0 : 100);
        m_manager->sendCommand(deviceId, QStringLiteral("set_position"), params);
    }
}

void MainWindow::appendLog(const QString &text)
{
    if (!m_log)
        return;
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_log->appendPlainText(QStringLiteral("[%1] %2").arg(time, text));
}
