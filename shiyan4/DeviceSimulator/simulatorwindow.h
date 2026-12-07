#ifndef SIMULATORWINDOW_H
#define SIMULATORWINDOW_H

#include <QMainWindow>
#include <QVector>

class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

class VirtualDevice;

class SimulatorWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit SimulatorWindow(QWidget *parent = nullptr);
    ~SimulatorWindow() override;

private slots:
    void toggleRunning();
    void onFaultDisconnect();
    void onInvalidFrames();
    void onHeartbeatPaused(bool paused);
    void onNoAckChanged(bool noAck);
    void onSuspendSelected();
    void onResumeSelected();
    void refreshTable();

private:
    void buildUi();
    void buildDevices();
    void destroyDevices();
    void appendLog(const QString &text);
    VirtualDevice *currentDevice() const;

    QLineEdit *m_hostEdit;
    QSpinBox *m_portSpin;
    QPushButton *m_runButton;
    QCheckBox *m_pauseHeartbeat;
    QCheckBox *m_noAck;
    QCheckBox *m_alarmSim;
    QTableWidget *m_table;
    QPlainTextEdit *m_log;

    QVector<VirtualDevice *> m_devices;
    bool m_running = false;
};

#endif // SIMULATORWINDOW_H
