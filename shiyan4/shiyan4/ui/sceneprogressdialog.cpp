#include "sceneprogressdialog.h"

#include "core/devicemanager.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QString statusText(int status)
{
    switch (status) {
    case 0: // Waiting
        return QStringLiteral("○ 等待");
    case 1: // Sending
        return QStringLiteral("→ 下发中");
    case 2: // Acked
        return QStringLiteral("… 已应答");
    case 3: // Success
        return QStringLiteral("✓ 成功");
    case 4: // Timeout
        return QStringLiteral("✗ 超时");
    case 5: // Offline
        return QStringLiteral("✗ 离线");
    case 6: // Failed
        return QStringLiteral("✗ 失败");
    case 7: // NoState
        return QStringLiteral("! 无状态");
    default:
        return QStringLiteral("-");
    }
}

QString statusColor(int status)
{
    switch (status) {
    case 1:
        return QStringLiteral("#2f6fed");
    case 2:
        return QStringLiteral("#d9822b");
    case 3:
        return QStringLiteral("#1f9d55");
    case 4:
    case 5:
    case 6:
        return QStringLiteral("#d64545");
    case 7:
        return QStringLiteral("#d9822b");
    default:
        return QStringLiteral("#7a8699");
    }
}

} // namespace

SceneProgressDialog::SceneProgressDialog(const QString &sceneName,
                                         const QList<SceneAction> &actions,
                                         DeviceManager *manager, QWidget *parent)
    : QDialog(parent)
    , m_summary(nullptr)
    , m_close(nullptr)
    , m_manager(manager)
{
    setWindowTitle(QStringLiteral("正在执行：%1").arg(sceneName));
    resize(620, 460);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("场景执行进度"), this);
    title->setStyleSheet(QStringLiteral("font-size:18px; font-weight:600; color:#1f2d3d;"));
    root->addWidget(title);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);
    grid->setColumnStretch(0, 1);

    int rowIndex = 0;
    for (const SceneAction &action : actions) {
        QString deviceText = action.deviceId;
        if (m_manager) {
            const DeviceInfo info = m_manager->device(action.deviceId);
            if (!info.name.isEmpty())
                deviceText = QStringLiteral("%1（%2）").arg(info.name, action.deviceId);
        }

        auto *nameLabel = new QLabel(
            QStringLiteral("%1 · %2").arg(deviceText, sceneCommandText(action.command)), this);
        nameLabel->setStyleSheet(QStringLiteral("color:#1f2d3d; font-size:13px;"));

        auto *statusLabel = new QLabel(statusText(0), this);
        statusLabel->setStyleSheet(QStringLiteral("color:#7a8699; font-size:13px;"));
        statusLabel->setMinimumWidth(90);

        auto *detailLabel = new QLabel(QString(), this);
        detailLabel->setStyleSheet(QStringLiteral("color:#7a8699; font-size:12px;"));
        detailLabel->setMinimumWidth(150);

        grid->addWidget(nameLabel, rowIndex, 0);
        grid->addWidget(statusLabel, rowIndex, 1);
        grid->addWidget(detailLabel, rowIndex, 2);

        Row row;
        row.name = nameLabel;
        row.status = statusLabel;
        row.detail = detailLabel;
        m_rows.append(row);
        ++rowIndex;
    }
    root->addLayout(grid);
    root->addStretch(1);

    m_summary = new QLabel(QStringLiteral("正在下发命令…"), this);
    m_summary->setWordWrap(true);
    m_summary->setStyleSheet(QStringLiteral("color:#334155; font-size:13px;"));
    root->addWidget(m_summary);

    auto *bottom = new QHBoxLayout;
    bottom->addStretch(1);
    m_close = new QPushButton(QStringLiteral("关闭"), this);
    m_close->setEnabled(false);
    bottom->addWidget(m_close);
    root->addLayout(bottom);

    connect(m_close, &QPushButton::clicked, this, &QDialog::accept);
}

void SceneProgressDialog::updateAction(int index, const QString &deviceId,
                                       const QString &command, int status,
                                       const QString &message)
{
    if (index < 0 || index >= m_rows.size())
        return;

    Row &row = m_rows[index];
    row.status->setText(statusText(status));
    row.status->setStyleSheet(QStringLiteral("color:%1; font-size:13px; font-weight:600;")
                                  .arg(statusColor(status)));
    row.detail->setText(message);
    row.detail->setToolTip(message);
    if (row.name->text().isEmpty()) {
        row.name->setText(QStringLiteral("%1 · %2").arg(deviceId, sceneCommandText(command)));
    }
}

void SceneProgressDialog::finish(const QString &summary, int successCount, int failCount)
{
    Q_UNUSED(successCount)
    Q_UNUSED(failCount)
    m_summary->setText(summary);
    m_summary->setStyleSheet(QStringLiteral("color:#1f2d3d; font-size:14px; font-weight:600;"));
    m_close->setEnabled(true);
    setWindowTitle(QStringLiteral("执行结束"));
}
