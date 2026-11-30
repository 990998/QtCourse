#include "departmentpage.h"
#include "database.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

DepartmentPage::DepartmentPage(QWidget *parent)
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
    QLabel *titleLabel = new QLabel(QStringLiteral("科室管理"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    titleLayout->addWidget(backButton);
    titleLayout->addSpacing(8);
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();

    QHBoxLayout *toolLayout = new QHBoxLayout;
    QPushButton *addButton = new QPushButton(QStringLiteral("添加"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *renameButton = new QPushButton(QStringLiteral("重命名"), this);
    QPushButton *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("dangerButton"));
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);

    toolLayout->addWidget(addButton);
    toolLayout->addWidget(renameButton);
    toolLayout->addWidget(deleteButton);
    toolLayout->addStretch();
    toolLayout->addWidget(refreshButton);

    m_table = new QTableView(this);
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("hintLabel"));

    rootLayout->addLayout(titleLayout);
    rootLayout->addLayout(toolLayout);
    rootLayout->addWidget(m_table, 1);
    rootLayout->addWidget(m_statusLabel);

    setupModel();

    connect(backButton, &QPushButton::clicked, this, &DepartmentPage::backRequested);
    connect(addButton, &QPushButton::clicked, this, &DepartmentPage::addDepartment);
    connect(renameButton, &QPushButton::clicked, this, &DepartmentPage::renameDepartment);
    connect(deleteButton, &QPushButton::clicked, this, &DepartmentPage::removeDepartment);
    connect(refreshButton, &QPushButton::clicked, this, &DepartmentPage::refresh);
}

void DepartmentPage::setupModel()
{
    m_model = new QSqlTableModel(this, Database::instance().database());
    m_model->setTable(QStringLiteral("Department"));
    m_model->setSort(1, Qt::AscendingOrder);
    m_model->select();
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));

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
    m_table->setColumnWidth(0, 180);
    m_table->setColumnWidth(1, 340);
    m_table->setColumnHidden(0, true);

    refresh();
}

void DepartmentPage::refresh()
{
    if (!m_model->select()) {
        m_statusLabel->setText(QStringLiteral("读取科室数据失败：%1").arg(m_model->lastError().text()));
        return;
    }
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));
    m_statusLabel->setText(QStringLiteral("共 %1 个科室").arg(m_model->rowCount()));
}

QString DepartmentPage::currentId() const
{
    const QModelIndex currentIndex = m_table->currentIndex();
    if (!currentIndex.isValid() || !m_table->model())
        return QString();
    return m_table->model()->index(currentIndex.row(), 0).data().toString();
}

QString DepartmentPage::currentName() const
{
    const QModelIndex currentIndex = m_table->currentIndex();
    if (!currentIndex.isValid() || !m_table->model())
        return QString();
    return m_table->model()->index(currentIndex.row(), 1).data().toString();
}

void DepartmentPage::addDepartment()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("新增科室"),
                                               QStringLiteral("科室名称："), QLineEdit::Normal,
                                               QString(), &ok)
                                 .trimmed();
    if (!ok || name.isEmpty())
        return;

    QSqlQuery checkQuery(Database::instance().database());
    checkQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM Department WHERE NAME = ?"));
    checkQuery.addBindValue(name);
    if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("无法添加"), QStringLiteral("该科室已存在。"));
        return;
    }

    QSqlQuery insertQuery(Database::instance().database());
    insertQuery.prepare(QStringLiteral("INSERT INTO Department(ID, NAME) VALUES(?, ?)"));
    insertQuery.addBindValue(Database::newId());
    insertQuery.addBindValue(name);
    if (!insertQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"),
                              QStringLiteral("写入数据库失败：%1").arg(insertQuery.lastError().text()));
        return;
    }

    refresh();
    m_statusLabel->setText(QStringLiteral("已添加科室“%1”").arg(name));
}

void DepartmentPage::renameDepartment()
{
    const QString id = currentId();
    const QString oldName = currentName();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要重命名的科室。"));
        return;
    }

    bool ok = false;
    const QString newName = QInputDialog::getText(this, QStringLiteral("重命名科室"),
                                                  QStringLiteral("科室名称："), QLineEdit::Normal,
                                                  oldName, &ok)
                                    .trimmed();
    if (!ok || newName.isEmpty() || newName == oldName)
        return;

    QSqlQuery checkQuery(Database::instance().database());
    checkQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM Department WHERE NAME = ? AND ID <> ?"));
    checkQuery.addBindValue(newName);
    checkQuery.addBindValue(id);
    if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("无法修改"), QStringLiteral("该科室名称已存在。"));
        return;
    }

    QSqlQuery updateQuery(Database::instance().database());
    updateQuery.prepare(QStringLiteral("UPDATE Department SET NAME = ? WHERE ID = ?"));
    updateQuery.addBindValue(newName);
    updateQuery.addBindValue(id);
    if (!updateQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"),
                              QStringLiteral("更新数据库失败：%1").arg(updateQuery.lastError().text()));
        return;
    }

    refresh();
    m_statusLabel->setText(QStringLiteral("科室已重命名为“%1”").arg(newName));
}

void DepartmentPage::removeDepartment()
{
    const QString id = currentId();
    const QString name = currentName();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要删除的科室。"));
        return;
    }

    QSqlQuery doctorQuery(Database::instance().database());
    doctorQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE DEPARTMENT_ID = ?"));
    doctorQuery.addBindValue(id);
    if (doctorQuery.exec() && doctorQuery.next() && doctorQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("无法删除"),
                             QStringLiteral("科室“%1”下仍有医生，请先调整医生所属科室。").arg(name));
        return;
    }

    if (QMessageBox::question(this, QStringLiteral("确认删除"),
                              QStringLiteral("确定要删除科室“%1”吗？").arg(name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }

    QSqlQuery deleteQuery(Database::instance().database());
    deleteQuery.prepare(QStringLiteral("DELETE FROM Department WHERE ID = ?"));
    deleteQuery.addBindValue(id);
    if (!deleteQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除数据库记录失败：%1").arg(deleteQuery.lastError().text()));
        return;
    }

    refresh();
    m_statusLabel->setText(QStringLiteral("已删除科室“%1”").arg(name));
}
