#include "historypage.h"
#include "database.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent)
    , m_table(nullptr)
    , m_model(nullptr)
    , m_statusLabel(nullptr)
{
    setObjectName(QStringLiteral("page"));

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 16, 20, 16);
    rootLayout->setSpacing(12);

    QHBoxLayout *titleLayout = new QHBoxLayout;
    QPushButton *backButton = new QPushButton(QStringLiteral("← 返回"), this);
    backButton->setObjectName(QStringLiteral("linkButton"));
    QLabel *titleLabel = new QLabel(QStringLiteral("操作记录"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    titleLayout->addWidget(backButton);
    titleLayout->addSpacing(8);
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();

    QHBoxLayout *toolLayout = new QHBoxLayout;
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    toolLayout->addWidget(refreshButton);
    toolLayout->addStretch();

    m_table = new QTableView(this);
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("hintLabel"));

    rootLayout->addLayout(titleLayout);
    rootLayout->addLayout(toolLayout);
    rootLayout->addWidget(m_table, 1);
    rootLayout->addWidget(m_statusLabel);

    m_model = new QSqlQueryModel(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(48);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->setColumnWidth(0, 280);
    m_table->setColumnWidth(1, 180);

    connect(backButton, &QPushButton::clicked, this, &HistoryPage::backRequested);
    connect(refreshButton, &QPushButton::clicked, this, &HistoryPage::refresh);

    refresh();
}

void HistoryPage::refresh()
{
    m_model->setQuery(QStringLiteral("SELECT h.`TIMESTAMP` AS `TIMESTAMP`, "
                                     "IFNULL(u.FULLNAME, '未知用户') AS FULLNAME, "
                                     "h.EVENT AS EVENT "
                                     "FROM `History` h LEFT JOIN `User` u ON h.USER_ID = u.ID "
                                     "ORDER BY h.`TIMESTAMP` DESC, h.ID DESC"),
                      Database::instance().database());

    while (m_model->canFetchMore())
        m_model->fetchMore();

    if (m_model->lastError().isValid()) {
        m_statusLabel->setText(QStringLiteral("读取操作记录失败：%1").arg(m_model->lastError().text()));
        return;
    }

    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("时间"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("用户"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("操作内容"));
    m_statusLabel->setText(QStringLiteral("共 %1 条操作记录").arg(m_model->rowCount()));
}
