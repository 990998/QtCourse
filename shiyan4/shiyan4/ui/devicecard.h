#ifndef DEVICECARD_H
#define DEVICECARD_H

#include "core/devicestate.h"

#include <QFrame>

class QLabel;
class QPushButton;

// 看板上的单台设备卡片。
class DeviceCard : public QFrame
{
    Q_OBJECT
public:
    explicit DeviceCard(QWidget *parent = nullptr);

    void setDevice(const DeviceInfo &info);
    QString deviceId() const { return m_info.id; }

signals:
    void actionRequested(const QString &deviceId);

private:
    void refreshAction();

    DeviceInfo m_info;
    QLabel *m_dot;
    QLabel *m_name;
    QLabel *m_meta;
    QLabel *m_state;
    QPushButton *m_action;
};

#endif // DEVICECARD_H
