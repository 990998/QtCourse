#include "devicecard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

DeviceCard::DeviceCard(QWidget *parent)
    : QFrame(parent)
    , m_dot(nullptr)
    , m_name(nullptr)
    , m_meta(nullptr)
    , m_state(nullptr)
    , m_action(nullptr)
{
    setObjectName(QStringLiteral("deviceCard"));
    setFixedSize(270, 156);
    setStyleSheet(QStringLiteral(
        "QFrame#deviceCard { background:#ffffff; border:1px solid #e3e7ee;"
        " border-radius:10px; }"
        "QLabel#cardName { font-size:15px; font-weight:600; color:#1f2d3d; }"
        "QLabel#cardMeta { color:#7a8699; font-size:12px; }"
        "QLabel#cardState { color:#334155; font-size:13px; }"
        "QPushButton { background:#2f6fed; color:#ffffff; border:none;"
        " border-radius:5px; padding:5px 14px; font-size:12px; }"
        "QPushButton:hover { background:#1f5fd8; }"
        "QPushButton:disabled { background:#c8d1e0; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(6);

    auto *top = new QHBoxLayout;
    top->setSpacing(6);
    m_dot = new QLabel(QStringLiteral("●"), this);
    m_dot->setStyleSheet(QStringLiteral("color:#c0c4cc; font-size:16px;"));
    m_name = new QLabel(this);
    m_name->setObjectName(QStringLiteral("cardName"));
    top->addWidget(m_dot);
    top->addWidget(m_name, 1);

    m_meta = new QLabel(this);
    m_meta->setObjectName(QStringLiteral("cardMeta"));
    m_state = new QLabel(this);
    m_state->setObjectName(QStringLiteral("cardState"));
    m_state->setWordWrap(true);

    root->addLayout(top);
    root->addWidget(m_meta);
    root->addWidget(m_state, 1);

    auto *bottom = new QHBoxLayout;
    bottom->addStretch(1);
    m_action = new QPushButton(this);
    m_action->setCursor(Qt::PointingHandCursor);
    bottom->addWidget(m_action);
    root->addLayout(bottom);

    connect(m_action, &QPushButton::clicked, this, [this] {
        if (!m_info.id.isEmpty())
            emit actionRequested(m_info.id);
    });
}

void DeviceCard::setDevice(const DeviceInfo &info)
{
    m_info = info;

    m_name->setText(info.name.isEmpty() ? info.id : info.name);
    m_meta->setText(QStringLiteral("%1 · %2").arg(info.room, info.typeName()));
    m_state->setText(info.stateText());
    m_dot->setStyleSheet(QStringLiteral("color:%1; font-size:16px;")
                             .arg(info.online ? QStringLiteral("#2ecc71")
                                              : QStringLiteral("#c0c4cc")));
    refreshAction();
}

void DeviceCard::refreshAction()
{
    const bool isSensor = (m_info.type == QLatin1String("sensor"));
    m_action->setVisible(!isSensor);
    if (isSensor)
        return;

    if (m_info.type == QLatin1String("curtain")) {
        const int position = m_info.state.value(QStringLiteral("position")).toInt(0);
        m_action->setText(position >= 50 ? QStringLiteral("关闭") : QStringLiteral("打开"));
    } else {
        const bool on = m_info.state.value(QStringLiteral("power")).toBool(false);
        m_action->setText(on ? QStringLiteral("关闭") : QStringLiteral("开启"));
    }

    m_action->setEnabled(m_info.online);
}
