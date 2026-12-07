#include "historypage.h"

#include "core/alertmanager.h"
#include "core/csvutil.h"
#include "core/devicemanager.h"
#include "data/dataservice.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLegend>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPen>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>

HistoryPage::HistoryPage(DataService *data, DeviceManager *manager, AlertManager *alerts,
                         QWidget *parent)
    : QWidget(parent)
    , m_data(data)
    , m_manager(manager)
    , m_alerts(alerts)
    , m_deviceCombo(nullptr)
    , m_metricCombo(nullptr)
    , m_rangeCombo(nullptr)
    , m_autoRefresh(nullptr)
    , m_ackButton(nullptr)
    , m_eventTable(nullptr)
    , m_eventModel(nullptr)
    , m_refreshTimer(new QTimer(this))
    , m_chart(new QtCharts::QChart)
    , m_chartView(nullptr)
    , m_series(new QtCharts::QLineSeries)
    , m_axisX(new QtCharts::QDateTimeAxis)
    , m_axisY(new QtCharts::QValueAxis)
{
    buildUi();

    connect(m_refreshTimer, &QTimer::timeout, this, [this] {
        refreshDevices();
        refreshChart();
        refreshEvents();
    });
    m_refreshTimer->start(5000);

    connect(manager, &DeviceManager::deviceAdded, this, [this](const DeviceInfo &) {
        refreshDevices();
        refreshChart();
    });
    connect(alerts, &AlertManager::alertChanged, this,
            [this](int, const QString &) {
                refreshEvents();
                refreshChart();
            });

    refreshDevices();
    refreshChart();
    refreshEvents();
}

void HistoryPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("历史曲线与告警"), this);
    title->setStyleSheet(QStringLiteral("font-size:20px; font-weight:600; color:#1f2d3d;"));
    root->addWidget(title);

    auto *controls = new QHBoxLayout;
    controls->addWidget(new QLabel(QStringLiteral("设备"), this));

    m_deviceCombo = new QComboBox(this);
    m_deviceCombo->setMinimumWidth(180);
    controls->addWidget(m_deviceCombo);

    controls->addWidget(new QLabel(QStringLiteral("指标"), this));
    m_metricCombo = new QComboBox(this);
    m_metricCombo->addItem(QStringLiteral("温度"), QStringLiteral("temperature"));
    m_metricCombo->addItem(QStringLiteral("湿度"), QStringLiteral("humidity"));
    controls->addWidget(m_metricCombo);

    controls->addWidget(new QLabel(QStringLiteral("时间范围"), this));
    m_rangeCombo = new QComboBox(this);
    m_rangeCombo->addItem(QStringLiteral("5 分钟"), 300);
    m_rangeCombo->addItem(QStringLiteral("30 分钟"), 1800);
    m_rangeCombo->addItem(QStringLiteral("2 小时"), 7200);
    m_rangeCombo->addItem(QStringLiteral("全部"), 0);
    m_rangeCombo->setCurrentIndex(1);
    controls->addWidget(m_rangeCombo);

    auto *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    controls->addWidget(refreshButton);

    auto *exportButton = new QPushButton(QStringLiteral("导出曲线 CSV"), this);
    controls->addWidget(exportButton);

    m_autoRefresh = new QCheckBox(QStringLiteral("自动刷新"), this);
    m_autoRefresh->setChecked(true);
    controls->addWidget(m_autoRefresh);
    controls->addStretch(1);
    root->addLayout(controls);

    m_chart->addSeries(m_series);
    m_series->setColor(QColor(QStringLiteral("#2f6fed")));
    QPen pen = m_series->pen();
    pen.setWidth(2);
    m_series->setPen(pen);

    m_axisX->setFormat(QStringLiteral("HH:mm:ss"));
    m_axisX->setTickCount(6);
    m_axisY->setLabelFormat(QStringLiteral("%.1f"));
    m_axisY->setTickCount(5);

    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisX);
    m_series->attachAxis(m_axisY);
    m_chart->legend()->hide();
    m_chart->setBackgroundBrush(QColor(QStringLiteral("#ffffff")));
    m_chart->setTitle(QStringLiteral("遥测曲线"));

    m_chartView = new QtCharts::QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(280);
    root->addWidget(m_chartView, 3);

    auto *eventHeader = new QHBoxLayout;
    auto *eventTitle = new QLabel(QStringLiteral("告警事件"), this);
    eventTitle->setStyleSheet(QStringLiteral("font-size:15px; font-weight:600; color:#1f2d3d;"));
    eventHeader->addWidget(eventTitle);
    eventHeader->addStretch(1);
    m_ackButton = new QPushButton(QStringLiteral("确认选中告警"), this);
    eventHeader->addWidget(m_ackButton);
    auto *exportEventsButton = new QPushButton(QStringLiteral("导出告警 CSV"), this);
    eventHeader->addWidget(exportEventsButton);
    root->addLayout(eventHeader);

    m_eventModel = new QStandardItemModel(this);
    m_eventModel->setHorizontalHeaderLabels({QStringLiteral("时间"),
                                             QStringLiteral("设备"),
                                             QStringLiteral("级别"),
                                             QStringLiteral("标题"),
                                             QStringLiteral("详情"),
                                             QStringLiteral("状态")});

    m_eventTable = new QTableView(this);
    m_eventTable->setModel(m_eventModel);
    m_eventTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_eventTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_eventTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_eventTable->setAlternatingRowColors(true);
    m_eventTable->verticalHeader()->setVisible(false);
    m_eventTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_eventTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_eventTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_eventTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    root->addWidget(m_eventTable, 2);

    connect(refreshButton, &QPushButton::clicked, this, &HistoryPage::refreshChart);
    connect(exportButton, &QPushButton::clicked, this, &HistoryPage::exportTelemetry);
    connect(m_deviceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshChart(); });
    connect(m_metricCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshChart(); });
    connect(m_rangeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshChart(); });
    connect(m_autoRefresh, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked)
            m_refreshTimer->start(5000);
        else
            m_refreshTimer->stop();
    });
    connect(m_ackButton, &QPushButton::clicked, this, &HistoryPage::acknowledgeSelected);
    connect(exportEventsButton, &QPushButton::clicked, this, &HistoryPage::exportEvents);
}

void HistoryPage::refreshDevices()
{
    const QString preferred = m_deviceCombo->currentData().toString();

    QStringList ids = m_data->telemetryDevices();
    const QList<DeviceInfo> devices = m_manager->devices();
    for (const DeviceInfo &info : devices) {
        if (info.type == QLatin1String("sensor") && !ids.contains(info.id))
            ids.append(info.id);
    }
    ids.sort();

    QSignalBlocker blocker(m_deviceCombo);
    m_deviceCombo->clear();
    for (const QString &id : ids) {
        QString name = id;
        const DeviceInfo info = m_manager->device(id);
        if (!info.name.isEmpty())
            name = QStringLiteral("%1（%2）").arg(info.name, id);
        m_deviceCombo->addItem(name, id);
    }

    int index = m_deviceCombo->findData(preferred);
    if (index < 0 && m_deviceCombo->count() > 0)
        index = 0;
    m_deviceCombo->setCurrentIndex(index);
}

void HistoryPage::refreshChart()
{
    const QString deviceId = m_deviceCombo->currentData().toString();
    const QString metric = m_metricCombo->currentData().toString();
    const int seconds = m_rangeCombo->currentData().toInt();

    m_series->clear();

    if (deviceId.isEmpty()) {
        m_chart->setTitle(QStringLiteral("暂无遥测数据"));
        const QDateTime now = QDateTime::currentDateTime();
        m_axisX->setRange(now.addSecs(-300), now);
        m_axisY->setRange(0, 100);
        return;
    }

    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const qint64 from = seconds > 0 ? now - seconds : 0;
    const QVector<TelemetryPoint> points = m_data->telemetry(deviceId, metric, from);

    const DeviceInfo info = m_manager->device(deviceId);
    const QString deviceName = info.name.isEmpty() ? deviceId : info.name;
    const QString metricName = metric == QLatin1String("humidity")
                                   ? QStringLiteral("湿度")
                                   : QStringLiteral("温度");
    m_chart->setTitle(QStringLiteral("%1 · %2（%3 个点）")
                          .arg(deviceName, metricName)
                          .arg(points.size()));

    if (points.isEmpty()) {
        const QDateTime end = QDateTime::fromSecsSinceEpoch(now);
        m_axisX->setRange(end.addSecs(-300), end);
        if (metric == QLatin1String("humidity"))
            m_axisY->setRange(0, 100);
        else
            m_axisY->setRange(15, 40);
        return;
    }

    double minValue = points.first().value;
    double maxValue = points.first().value;
    for (const TelemetryPoint &point : points) {
        m_series->append(static_cast<qreal>(point.timestamp) * 1000.0, point.value);
        minValue = qMin(minValue, point.value);
        maxValue = qMax(maxValue, point.value);
    }

    qint64 minTime = points.first().timestamp;
    qint64 maxTime = points.last().timestamp;
    if (maxTime - minTime < 10)
        maxTime = minTime + 10;
    m_axisX->setRange(QDateTime::fromSecsSinceEpoch(minTime),
                      QDateTime::fromSecsSinceEpoch(maxTime));

    double span = maxValue - minValue;
    if (span < 1.0)
        span = 1.0;
    double lower = minValue - span * 0.15;
    double upper = maxValue + span * 0.15;
    if (metric == QLatin1String("humidity")) {
        lower = qMax(0.0, lower);
        upper = qMin(100.0, upper);
    } else {
        lower = qMax(0.0, lower);
    }
    m_axisY->setRange(lower, upper);
}

void HistoryPage::refreshEvents()
{
    m_eventModel->removeRows(0, m_eventModel->rowCount());

    const QList<EventRecord> records = m_data->events(200);
    for (const EventRecord &record : records) {
        auto *timeItem = new QStandardItem(
            QDateTime::fromSecsSinceEpoch(record.timestamp)
                .toString(QStringLiteral("MM-dd HH:mm:ss")));
        timeItem->setData(record.id, Qt::UserRole);

        QString deviceName = record.deviceId;
        const DeviceInfo info = m_manager->device(record.deviceId);
        if (!info.name.isEmpty())
            deviceName = QStringLiteral("%1（%2）").arg(info.name, record.deviceId);

        auto *deviceItem = new QStandardItem(deviceName);
        auto *levelItem = new QStandardItem(
            record.level == QLatin1String("warning") ? QStringLiteral("告警")
                                                     : QStringLiteral("恢复"));
        levelItem->setForeground(record.level == QLatin1String("warning")
                                     ? QColor(QStringLiteral("#d64545"))
                                     : QColor(QStringLiteral("#1f9d55")));
        auto *titleItem = new QStandardItem(record.title);
        auto *detailItem = new QStandardItem(record.detail);
        auto *statusItem = new QStandardItem(record.acknowledged
                                                 ? QStringLiteral("已确认")
                                                 : QStringLiteral("未确认"));
        statusItem->setForeground(record.acknowledged
                                      ? QColor(QStringLiteral("#7a8699"))
                                      : QColor(QStringLiteral("#d9822b")));

        m_eventModel->appendRow({timeItem, deviceItem, levelItem,
                                 titleItem, detailItem, statusItem});
    }
}

void HistoryPage::acknowledgeSelected()
{
    const QModelIndex current = m_eventTable->currentIndex();
    if (!current.isValid())
        return;

    const QModelIndex first = m_eventModel->index(current.row(), 0);
    const int eventId = m_eventModel->data(first, Qt::UserRole).toInt();
    if (eventId <= 0)
        return;

    m_data->acknowledgeEvent(eventId);
    refreshEvents();
}

void HistoryPage::exportTelemetry()
{
    const QString deviceId = m_deviceCombo->currentData().toString();
    if (deviceId.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出遥测"),
                                 QStringLiteral("当前没有可导出的设备。"));
        return;
    }

    const QString metric = m_metricCombo->currentData().toString();
    const int seconds = m_rangeCombo->currentData().toInt();
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const qint64 from = seconds > 0 ? now - seconds : 0;
    const QVector<TelemetryPoint> points = m_data->telemetry(deviceId, metric, from);

    if (points.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出遥测"),
                                 QStringLiteral("当前筛选条件下没有遥测数据。"));
        return;
    }

    const DeviceInfo info = m_manager->device(deviceId);
    const QString deviceName = info.name.isEmpty() ? deviceId : info.name;
    const QString metricName = metric == QLatin1String("humidity")
                                   ? QStringLiteral("湿度")
                                   : QStringLiteral("温度");

    const QStringList header = {QStringLiteral("时间"),
                                QStringLiteral("设备ID"),
                                QStringLiteral("设备名称"),
                                QStringLiteral("指标"),
                                QStringLiteral("数值"),
                                QStringLiteral("Unix时间戳(秒)")};

    QList<QStringList> rows;
    rows.reserve(points.size());
    for (const TelemetryPoint &point : points) {
        rows.append({QDateTime::fromSecsSinceEpoch(point.timestamp)
                         .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")),
                     deviceId,
                     deviceName,
                     metricName,
                     QString::number(point.value, 'f', 2),
                     QString::number(point.timestamp)});
    }

    const QString defaultName = QStringLiteral("telemetry_%1_%2_%3.csv")
                                    .arg(deviceId, metric,
                                         QDateTime::currentDateTime()
                                             .toString(QStringLiteral("yyyyMMdd_HHmmss")));
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出遥测数据"),
        QDir::home().filePath(defaultName), QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;

    QString error;
    if (!CsvUtil::writeRows(path, header, rows, &error)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"), error);
        return;
    }

    QMessageBox::information(this, QStringLiteral("导出成功"),
                             QStringLiteral("已导出 %1 条记录到：\n%2")
                                 .arg(rows.size())
                                 .arg(path));
}

void HistoryPage::exportEvents()
{
    const QList<EventRecord> records = m_data->events(500);
    if (records.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出告警"),
                                 QStringLiteral("当前没有告警事件可导出。"));
        return;
    }

    const QStringList header = {QStringLiteral("时间"),
                                QStringLiteral("设备ID"),
                                QStringLiteral("设备名称"),
                                QStringLiteral("级别"),
                                QStringLiteral("标题"),
                                QStringLiteral("详情"),
                                QStringLiteral("是否确认")};

    QList<QStringList> rows;
    rows.reserve(records.size());
    for (const EventRecord &record : records) {
        const DeviceInfo info = m_manager->device(record.deviceId);
        const QString deviceName = info.name.isEmpty() ? record.deviceId : info.name;
        rows.append({QDateTime::fromSecsSinceEpoch(record.timestamp)
                         .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")),
                     record.deviceId,
                     deviceName,
                     record.level == QLatin1String("warning")
                         ? QStringLiteral("告警")
                         : QStringLiteral("恢复"),
                     record.title,
                     record.detail,
                     record.acknowledged ? QStringLiteral("已确认")
                                         : QStringLiteral("未确认")});
    }

    const QString defaultName = QStringLiteral("events_%1.csv")
                                    .arg(QDateTime::currentDateTime()
                                             .toString(QStringLiteral("yyyyMMdd_HHmmss")));
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出告警事件"),
        QDir::home().filePath(defaultName), QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;

    QString error;
    if (!CsvUtil::writeRows(path, header, rows, &error)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"), error);
        return;
    }

    QMessageBox::information(this, QStringLiteral("导出成功"),
                             QStringLiteral("已导出 %1 条事件到：\n%2")
                                 .arg(rows.size())
                                 .arg(path));
}
