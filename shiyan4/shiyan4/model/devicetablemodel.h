#ifndef DEVICETABLEMODEL_H
#define DEVICETABLEMODEL_H

#include "core/devicestate.h"

#include <QAbstractTableModel>
#include <QString>
#include <QVector>

class DeviceTableModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column {
        NameColumn = 0,
        IdColumn,
        TypeColumn,
        RoomColumn,
        StatusColumn,
        LastSeenColumn,
        StateColumn,
        ColumnCount
    };

    explicit DeviceTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void upsert(const DeviceInfo &info);
    void touchTimes();

private:
    int indexOf(const QString &deviceId) const;
    static QString relativeTime(qint64 timestamp);

    QVector<DeviceInfo> m_devices;
};

#endif // DEVICETABLEMODEL_H
