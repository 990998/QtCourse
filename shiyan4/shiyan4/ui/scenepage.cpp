#include "scenepage.h"

#include "core/devicemanager.h"
#include "core/scennerunner.h"
#include "data/dataservice.h"
#include "ui/sceneprogressdialog.h"

#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

ScenePage::ScenePage(SceneRunner *runner, DataService *data, DeviceManager *manager,
                     QWidget *parent)
    : QWidget(parent)
    , m_runner(runner)
    , m_data(data)
    , m_manager(manager)
    , m_lastResult(nullptr)
{
    buildUi();

    connect(m_runner, &SceneRunner::runStarted, this, [this](int total) {
        for (QPushButton *button : m_runButtons)
            button->setEnabled(false);
        if (m_lastResult)
            m_lastResult->setText(QStringLiteral("正在执行，共 %1 个动作…").arg(total));
    });

    connect(m_runner, &SceneRunner::runFinished, this,
            [this](const QString &summary, int successCount, int failCount) {
                Q_UNUSED(successCount)
                Q_UNUSED(failCount)
                for (QPushButton *button : m_runButtons)
                    button->setEnabled(true);
                if (m_lastResult)
                    m_lastResult->setText(QStringLiteral("上次执行：%1").arg(summary));
            });
}

void ScenePage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("场景联动"), this);
    title->setStyleSheet(QStringLiteral("font-size:20px; font-weight:600; color:#1f2d3d;"));
    root->addWidget(title);

    auto *subtitle = new QLabel(
        QStringLiteral("一键下发多条设备命令，逐条等待设备应答与状态回报；离线设备会被标记失败。"),
        this);
    subtitle->setStyleSheet(QStringLiteral("color:#7a8699; font-size:13px;"));
    root->addWidget(subtitle);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *content = new QWidget(scroll);
    auto *grid = new QGridLayout(content);
    grid->setContentsMargins(0, 8, 0, 8);
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(14);
    grid->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    const QList<Scene> scenes = m_data->scenes();
    if (scenes.isEmpty()) {
        auto *empty = new QLabel(
            QStringLiteral("场景数据未加载。请检查 smarthome.db 是否创建成功。"), content);
        empty->setStyleSheet(QStringLiteral("color:#d64545; font-size:13px;"));
        grid->addWidget(empty, 0, 0);
    }

    int cardIndex = 0;
    for (const Scene &scene : scenes) {
        auto *card = new QFrame(content);
        card->setObjectName(QStringLiteral("sceneCard"));
        card->setFixedSize(320, 230);
        card->setStyleSheet(QStringLiteral(
            "QFrame#sceneCard { background:#ffffff; border:1px solid #e3e7ee;"
            " border-radius:10px; }"
            "QPushButton { background:#2f6fed; color:#ffffff; border:none;"
            " border-radius:5px; padding:7px 16px; font-size:13px; }"
            "QPushButton:hover { background:#1f5fd8; }"
            "QPushButton:disabled { background:#c8d1e0; }"));

        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(16, 14, 16, 14);
        cardLayout->setSpacing(8);

        auto *name = new QLabel(scene.name, card);
        name->setStyleSheet(QStringLiteral("font-size:18px; font-weight:600; color:#1f2d3d;"));
        cardLayout->addWidget(name);

        auto *count = new QLabel(QStringLiteral("%1 个动作").arg(scene.actionCount), card);
        count->setStyleSheet(QStringLiteral("color:#7a8699; font-size:12px;"));
        cardLayout->addWidget(count);

        auto *preview = new QLabel(actionPreview(scene), card);
        preview->setWordWrap(true);
        preview->setStyleSheet(QStringLiteral("color:#475569; font-size:12px;"));
        preview->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        cardLayout->addWidget(preview, 1);

        auto *button = new QPushButton(QStringLiteral("执行场景"), card);
        button->setCursor(Qt::PointingHandCursor);
        button->setEnabled(m_runner != nullptr && !m_runner->isRunning());
        connect(button, &QPushButton::clicked, this, [this, scene] { runScene(scene); });
        cardLayout->addWidget(button);

        m_runButtons.append(button);
        grid->addWidget(card, cardIndex / 3, cardIndex % 3);
        ++cardIndex;
    }

    scroll->setWidget(content);
    root->addWidget(scroll, 1);

    m_lastResult = new QLabel(QStringLiteral("还没有执行过场景。"), this);
    m_lastResult->setWordWrap(true);
    m_lastResult->setStyleSheet(QStringLiteral("color:#334155; font-size:13px;"));
    root->addWidget(m_lastResult);
}

QString ScenePage::actionPreview(const Scene &scene) const
{
    const QList<SceneAction> actions = m_data->actions(scene.id);
    QStringList lines;
    for (int i = 0; i < actions.size() && i < 5; ++i) {
        const SceneAction &action = actions.at(i);
        QString deviceName = action.deviceId;
        if (m_manager) {
            const DeviceInfo info = m_manager->device(action.deviceId);
            if (!info.name.isEmpty())
                deviceName = info.name;
        }
        lines.append(QStringLiteral("· %1 %2").arg(deviceName, sceneCommandText(action.command)));
    }
    if (actions.size() > 5)
        lines.append(QStringLiteral("· …"));
    return lines.join(QLatin1Char('\n'));
}

void ScenePage::runScene(const Scene &scene)
{
    if (!m_runner || m_runner->isRunning())
        return;

    const QList<SceneAction> actions = m_data->actions(scene.id);
    auto *dialog = new SceneProgressDialog(scene.name, actions, m_manager, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();

    connect(m_runner, &SceneRunner::actionStateChanged,
            dialog, &SceneProgressDialog::updateAction);
    connect(m_runner, &SceneRunner::runFinished,
            dialog, &SceneProgressDialog::finish);

    m_runner->start(scene.id);
}
