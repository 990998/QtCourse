#include "simulatorwindow.h"

#include "virtualdevice.h"

#include <QCheckBox>
#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStringList>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {

struct DeviceDefinition {
    QString id;
    QString name;
    QString type;
    QString room;
};

} // namespace

SimulatorWindow::SimulatorWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_hostEdit(nullptr)
    , m_portSpin(nullptr)
    , m_runButton(nullptr)
    , m_pauseHeartbeat(nullptr)
    , m_noAck(nullptr)
    , m_alarmSim(nullptr)
    , m_table(nullptr)
    , m_log(nullptr)
{
    setWindowTitle(QStringLiteral("设备模拟器 - DeviceSimulator"));
    resize(900, 640);
    buildUi();

    // 便于自动化测试与演示：
    //   DeviceSimulator.exe --auto
    //   DeviceSimulator.exe --auto --no-heartbeat
    //   DeviceSimulator.exe --auto --no-ack
    const QStringList arguments = QCoreApplication::arguments();
    if (arguments.contains(QStringLiteral("--no-heartbeat")))
        m_pauseHeartbeat->setChecked(true);
    if (arguments.contains(QStringLiteral("--no-ack")))
        m_noAck->setChecked(true);
    if (arguments.contains(QStringLiteral("--alarm")))
        m_alarmSim->setChecked(true);
    if (arguments.contains(QStringLiteral("--auto")))
        QTimer::singleShot(300, this, &SimulatorWindow::toggleRunning);
    const int suspendIndex = arguments.indexOf(QStringLiteral("--suspend"));
    if (suspendIndex >= 0 && suspendIndex + 1 < arguments.size()) {
        const QString deviceId = arguments.at(suspendIndex + 1);
        QTimer::singleShot(3500, this, [this, deviceId] {
            for (VirtualDevice *device : m_devices) {
                if (device->id() == deviceId) {
                    device->setSuspended(true);
                    appendLog(QStringLiteral("[%1] 按参数要求挂起").arg(deviceId));
                }
            }
            refreshTable();
        });
    }
}

SimulatorWindow::~SimulatorWindow()
{
    destroyDevices();
}

void SimulatorWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    auto *serverBox = new QGroupBox(QStringLiteral("服务器"), central);
    auto *serverLayout = new QHBoxLayout(serverBox);
    serverLayout->addWidget(new QLabel(QStringLiteral("地址"), serverBox));
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), serverBox);
    m_hostEdit->setFixedWidth(140);
    serverLayout->addWidget(m_hostEdit);
    serverLayout->addWidget(new QLabel(QStringLiteral("端口"), serverBox));
    m_portSpin = new QSpinBox(serverBox);
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(9000);
    serverLayout->addWidget(m_portSpin);
    m_runButton = new QPushButton(QStringLiteral("启动模拟"), serverBox);
    serverLayout->addWidget(m_runButton);
    serverLayout->addStretch(1);
    root->addWidget(serverBox);

    auto *faultBox = new QGroupBox(QStringLiteral("故障注入"), central);
    auto *faultLayout = new QVBoxLayout(faultBox);
    auto *faultRow1 = new QHBoxLayout;

    auto *disconnectButton = new QPushButton(QStringLiteral("全部断线"), faultBox);
    auto *invalidButton = new QPushButton(QStringLiteral("发送非法报文"), faultBox);
    auto *suspendButton = new QPushButton(QStringLiteral("选中离线"), faultBox);
    auto *resumeButton = new QPushButton(QStringLiteral("恢复选中"), faultBox);

    faultRow1->addWidget(disconnectButton);
    faultRow1->addWidget(invalidButton);
    faultRow1->addSpacing(12);
    faultRow1->addWidget(suspendButton);
    faultRow1->addWidget(resumeButton);
    faultRow1->addStretch(1);
    faultLayout->addLayout(faultRow1);

    auto *faultRow2 = new QHBoxLayout;
    m_pauseHeartbeat = new QCheckBox(QStringLiteral("暂停心跳"), faultBox);
    m_noAck = new QCheckBox(QStringLiteral("不应答命令"), faultBox);
    m_alarmSim = new QCheckBox(QStringLiteral("模拟温湿度超限"), faultBox);
    faultRow2->addWidget(m_pauseHeartbeat);
    faultRow2->addWidget(m_noAck);
    faultRow2->addWidget(m_alarmSim);
    faultRow2->addStretch(1);
    faultLayout->addLayout(faultRow2);
    root->addWidget(faultBox);

    m_table = new QTableWidget(0, 5, central);
    m_table->setHorizontalHeaderLabels({QStringLiteral("设备ID"),
                                        QStringLiteral("名称"),
                                        QStringLiteral("类型"),
                                        QStringLiteral("连接"),
                                        QStringLiteral("当前状态")});
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    root->addWidget(m_table, 2);

    m_log = new QPlainTextEdit(central);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(3000);
    root->addWidget(m_log, 3);

    auto *tip = new QLabel(QStringLiteral(
                               "使用顺序：先启动 SmartHome（监听 9000），再点“启动模拟”；"
                               "设备每 5 秒发心跳，断线后 3 秒自动重连。"),
                           central);
    tip->setStyleSheet(QStringLiteral("color:#7a8699;"));
    root->addWidget(tip);

    setCentralWidget(central);

    connect(m_runButton, &QPushButton::clicked, this, &SimulatorWindow::toggleRunning);
    connect(disconnectButton, &QPushButton::clicked, this, &SimulatorWindow::onFaultDisconnect);
    connect(invalidButton, &QPushButton::clicked, this, &SimulatorWindow::onInvalidFrames);
    connect(suspendButton, &QPushButton::clicked, this, &SimulatorWindow::onSuspendSelected);
    connect(resumeButton, &QPushButton::clicked, this, &SimulatorWindow::onResumeSelected);
    connect(m_pauseHeartbeat, &QCheckBox::toggled, this, &SimulatorWindow::onHeartbeatPaused);
    connect(m_noAck, &QCheckBox::toggled, this, &SimulatorWindow::onNoAckChanged);
    connect(m_alarmSim, &QCheckBox::toggled, this, [this](bool enabled) {
        for (VirtualDevice *device : m_devices)
            device->setSimulateAlarm(enabled);
    });
}

void SimulatorWindow::toggleRunning()
{
    if (!m_running) {
        buildDevices();
        for (VirtualDevice *device : m_devices)
            device->start();

        m_running = true;
        m_runButton->setText(QStringLiteral("停止模拟"));
        m_hostEdit->setEnabled(false);
        m_portSpin->setEnabled(false);
        appendLog(QStringLiteral("已启动 %1 台虚拟设备，连接 %2:%3")
                      .arg(m_devices.size())
                      .arg(m_hostEdit->text())
                      .arg(m_portSpin->value()));
    } else {
        destroyDevices();
        m_running = false;
        m_runButton->setText(QStringLiteral("启动模拟"));
        m_hostEdit->setEnabled(true);
        m_portSpin->setEnabled(true);
        appendLog(QStringLiteral("已停止全部设备"));
    }
}

void SimulatorWindow::buildDevices()
{
    const DeviceDefinition definitions[] = {
        {QStringLiteral("light-01"), QStringLiteral("客厅主灯"), QStringLiteral("light"),
         QStringLiteral("客厅")},
        {QStringLiteral("light-02"), QStringLiteral("卧室灯"), QStringLiteral("light"),
         QStringLiteral("卧室")},
        {QStringLiteral("curtain-01"), QStringLiteral("客厅窗帘"), QStringLiteral("curtain"),
         QStringLiteral("客厅")},
        {QStringLiteral("ac-01"), QStringLiteral("客厅空调"), QStringLiteral("ac"),
         QStringLiteral("客厅")},
        {QStringLiteral("sensor-01"), QStringLiteral("客厅温湿度"), QStringLiteral("sensor"),
         QStringLiteral("客厅")},
        {QStringLiteral("sensor-02"), QStringLiteral("卧室温湿度"), QStringLiteral("sensor"),
         QStringLiteral("卧室")},
    };

    for (const DeviceDefinition &definition : definitions) {
        VirtualDevice::Config config;
        config.id = definition.id;
        config.name = definition.name;
        config.type = definition.type;
        config.room = definition.room;
        config.host = m_hostEdit->text().trimmed();
        config.port = static_cast<quint16>(m_portSpin->value());

        auto *device = new VirtualDevice(config, this);
        connect(device, &VirtualDevice::logMessage, this,
                [this, device](const QString &text) {
                    appendLog(QStringLiteral("[%1] %2").arg(device->id(), text));
                });
        connect(device, &VirtualDevice::stateChanged, this, &SimulatorWindow::refreshTable);

        device->setHeartbeatPaused(m_pauseHeartbeat->isChecked());
        device->setNoAck(m_noAck->isChecked());
        device->setSimulateAlarm(m_alarmSim->isChecked());

        m_devices.append(device);
    }
}

void SimulatorWindow::destroyDevices()
{
    for (VirtualDevice *device : m_devices)
        device->stop();
    qDeleteAll(m_devices);
    m_devices.clear();
    m_table->setRowCount(0);
}

void SimulatorWindow::onFaultDisconnect()
{
    if (m_devices.isEmpty()) {
        appendLog(QStringLiteral("请先启动模拟"));
        return;
    }
    for (VirtualDevice *device : m_devices)
        device->forceDisconnect();
}

void SimulatorWindow::onInvalidFrames()
{
    if (m_devices.isEmpty()) {
        appendLog(QStringLiteral("请先启动模拟"));
        return;
    }
    for (VirtualDevice *device : m_devices)
        device->sendInvalidFrame();
}

VirtualDevice *SimulatorWindow::currentDevice() const
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_devices.size())
        return nullptr;
    return m_devices.at(row);
}

void SimulatorWindow::onSuspendSelected()
{
    VirtualDevice *device = currentDevice();
    if (!device) {
        appendLog(QStringLiteral("请先在设备表中选中一台设备"));
        return;
    }
    device->setSuspended(true);
    refreshTable();
}

void SimulatorWindow::onResumeSelected()
{
    VirtualDevice *device = currentDevice();
    if (!device) {
        appendLog(QStringLiteral("请先在设备表中选中一台设备"));
        return;
    }
    device->setSuspended(false);
    refreshTable();
}

void SimulatorWindow::onHeartbeatPaused(bool paused)
{
    for (VirtualDevice *device : m_devices)
        device->setHeartbeatPaused(paused);
}

void SimulatorWindow::onNoAckChanged(bool noAck)
{
    for (VirtualDevice *device : m_devices)
        device->setNoAck(noAck);
}

void SimulatorWindow::refreshTable()
{
    m_table->setRowCount(m_devices.size());
    for (int row = 0; row < m_devices.size(); ++row) {
        VirtualDevice *device = m_devices.at(row);
        m_table->setItem(row, 0, new QTableWidgetItem(device->id()));
        m_table->setItem(row, 1, new QTableWidgetItem(device->name()));
        m_table->setItem(row, 2, new QTableWidgetItem(device->typeName()));

        auto *onlineItem = new QTableWidgetItem(device->isOnline()
                                                    ? QStringLiteral("在线")
                                                    : QStringLiteral("离线"));
        onlineItem->setForeground(device->isOnline() ? QColor(QStringLiteral("#1f9d55"))
                                                     : QColor(QStringLiteral("#909399")));
        m_table->setItem(row, 3, onlineItem);
        m_table->setItem(row, 4, new QTableWidgetItem(device->stateText()));
    }
}

void SimulatorWindow::appendLog(const QString &text)
{
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_log->appendPlainText(QStringLiteral("[%1] %2").arg(time, text));
}
