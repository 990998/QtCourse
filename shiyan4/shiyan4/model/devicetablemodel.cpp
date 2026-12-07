#include "devicetablemodel.h"

#include "core/protocol.h"

#include <QColor>

DeviceTableModel::DeviceTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int DeviceTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_devices.size();
}

int DeviceTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant DeviceTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_devices.size())
        return QVariant();

    const DeviceInfo &info = m_devices.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case NameColumn:
            return info.name;
        case IdColumn:
            return info.id;
        case TypeColumn:
            return info.typeName();
        case RoomColumn:
            return info.room;
        case StatusColumn:
            return info.online ? QStringLiteral("在线") : QStringLiteral("离线");
        case LastSeenColumn:
            return relativeTime(info.lastSeen);
        case StateColumn:
            return info.stateText();
        default:
            break;
        }
    } else if (role == Qt::ForegroundRole && index.column() == StatusColumn) {
        return info.online ? QColor(QStringLiteral("#1f9d55"))
                           : QColor(QStringLiteral("#909399"));
    } else if (role == Qt::TextAlignmentRole) {
        if (index.column() == StatusColumn)
            return int(Qt::AlignCenter);
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    } else if (role == Qt::ToolTipRole) {
        return info.stateText();
    }

    return QVariant();
}

QVariant DeviceTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal)
        return QVariant();

    switch (section) {
    case NameColumn:
        return QStringLiteral("名称");
    case IdColumn:
        return QStringLiteral("设备ID");
    case TypeColumn:
        return QStringLiteral("类型");
    case RoomColumn:
        return QStringLiteral("房间");
    case StatusColumn:
        return QStringLiteral("状态");
    case LastSeenColumn:
        return QStringLiteral("最后心跳");
    case StateColumn:
        return QStringLiteral("当前状态");
    default:
        return QVariant();
    }
}

void DeviceTableModel::upsert(const DeviceInfo &info)
{
    const int row = indexOf(info.id);
    if (row < 0) {
        beginInsertRows(QModelIndex(), m_devices.size(), m_devices.size());
        m_devices.append(info);
        endInsertRows();
        return;
    }

    m_devices[row] = info;
    emit dataChanged(index(row, 0), index(row, ColumnCount - 1));
}

void DeviceTableModel::touchTimes()
{
    if (m_devices.isEmpty())
        return;
    emit dataChanged(index(0, LastSeenColumn),
                     index(m_devices.size() - 1, LastSeenColumn),
                     {Qt::DisplayRole});
}

int DeviceTableModel::indexOf(const QString &deviceId) const
{
    for (int i = 0; i < m_devices.size(); ++i) {
        if (m_devices.at(i).id == deviceId)
            return i;
    }
    return -1;
}

QString DeviceTableModel::relativeTime(qint64 timestamp)
{
    if (timestamp <= 0)
        return QStringLiteral("-");

    const qint64 delta = Protocol::nowSec() - timestamp;
    if (delta < 2)
        return QStringLiteral("刚刚");
    if (delta < 60)
        return QStringLiteral("%1 秒前").arg(delta);
    if (delta < 3600)
        return QStringLiteral("%1 分钟前").arg(delta / 60);
    return QStringLiteral("%1 小时前").arg(delta / 3600);
}
