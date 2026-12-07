#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>

class QCheckBox;
class QComboBox;
class QPushButton;
class QStandardItemModel;
class QTableView;
class QTimer;

class AlertManager;
class DataService;
class DeviceManager;

namespace QtCharts {
class QChart;
class QChartView;
class QDateTimeAxis;
class QLineSeries;
class QValueAxis;
}

// 历史曲线 + 告警事件列表。
class HistoryPage : public QWidget
{
    Q_OBJECT
public:
    HistoryPage(DataService *data, DeviceManager *manager, AlertManager *alerts,
                QWidget *parent = nullptr);

private slots:
    void refreshDevices();
    void refreshChart();
    void refreshEvents();
    void acknowledgeSelected();
    void exportTelemetry();
    void exportEvents();

private:
    void buildUi();

    DataService *m_data;
    DeviceManager *m_manager;
    AlertManager *m_alerts;

    QComboBox *m_deviceCombo;
    QComboBox *m_metricCombo;
    QComboBox *m_rangeCombo;
    QCheckBox *m_autoRefresh;
    QPushButton *m_ackButton;
    QTableView *m_eventTable;
    QStandardItemModel *m_eventModel;
    QTimer *m_refreshTimer;

    QtCharts::QChart *m_chart;
    QtCharts::QChartView *m_chartView;
    QtCharts::QLineSeries *m_series;
    QtCharts::QDateTimeAxis *m_axisX;
    QtCharts::QValueAxis *m_axisY;
};

#endif // HISTORYPAGE_H
