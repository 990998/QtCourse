#include "doctorpage.h"
#include "database.h"
#include "doctoreditdialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

DoctorPage::DoctorPage(QWidget *parent)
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
    QLabel *titleLabel = new QLabel(QStringLiteral("医生管理"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    titleLayout->addWidget(backButton);
    titleLayout->addSpacing(8);
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();

    QHBoxLayout *toolLayout = new QHBoxLayout;
    QPushButton *addButton = new QPushButton(QStringLiteral("添加"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *editButton = new QPushButton(QStringLiteral("修改"), this);
    QPushButton *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("dangerButton"));
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);

    toolLayout->addWidget(addButton);
    toolLayout->addWidget(editButton);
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

    connect(backButton, &QPushButton::clicked, this, &DoctorPage::backRequested);
    connect(addButton, &QPushButton::clicked, this, &DoctorPage::addDoctor);
    connect(editButton, &QPushButton::clicked, this, &DoctorPage::editDoctor);
    connect(deleteButton, &QPushButton::clicked, this, &DoctorPage::removeDoctor);
    connect(refreshButton, &QPushButton::clicked, this, &DoctorPage::refresh);
    connect(m_table, &QTableView::doubleClicked, this, &DoctorPage::editDoctor);
}

void DoctorPage::setupModel()
{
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
    m_table->setColumnWidth(0, 120);
    m_table->setColumnWidth(1, 180);
    m_table->setColumnWidth(2, 180);
    m_table->setColumnHidden(0, true);

    refresh();
}

void DoctorPage::refresh()
{
    m_model->setQuery(QStringLiteral("SELECT d.ID AS ID, d.EMPLOYEENO AS EMPLOYEENO, d.NAME AS NAME, "
                                     "IFNULL(dep.NAME, '未分配') AS DEPARTMENT "
                                     "FROM Doctor d LEFT JOIN Department dep ON d.DEPARTMENT_ID = dep.ID "
                                     "ORDER BY d.EMPLOYEENO"),
                      Database::instance().database());

    while (m_model->canFetchMore())
        m_model->fetchMore();

    if (m_model->lastError().isValid()) {
        m_statusLabel->setText(QStringLiteral("读取医生数据失败：%1").arg(m_model->lastError().text()));
        return;
    }

    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("工号"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("科室"));
    m_table->setColumnHidden(0, true);
    m_statusLabel->setText(QStringLiteral("共 %1 名医生").arg(m_model->rowCount()));
}

QString DoctorPage::currentId() const
{
    const QModelIndex currentIndex = m_table->currentIndex();
    if (!currentIndex.isValid() || !m_table->model())
        return QString();
    return m_table->model()->index(currentIndex.row(), 0).data().toString();
}

QString DoctorPage::currentEmployeeNo() const
{
    const QModelIndex currentIndex = m_table->currentIndex();
    if (!currentIndex.isValid() || !m_table->model())
        return QString();
    return m_table->model()->index(currentIndex.row(), 1).data().toString();
}

void DoctorPage::addDoctor()
{
    DoctorEditDialog dialog(this, false);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery checkQuery(Database::instance().database());
    checkQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE EMPLOYEENO = ?"));
    checkQuery.addBindValue(dialog.employeeNo());
    if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("无法添加"), QStringLiteral("该工号已存在。"));
        return;
    }

    QSqlQuery insertQuery(Database::instance().database());
    insertQuery.prepare(QStringLiteral("INSERT INTO Doctor(ID, EMPLOYEENO, NAME, DEPARTMENT_ID) "
                                       "VALUES(?, ?, ?, ?)"));
    insertQuery.addBindValue(Database::newId());
    insertQuery.addBindValue(dialog.employeeNo());
    insertQuery.addBindValue(dialog.doctorName());
    insertQuery.addBindValue(dialog.departmentId().isEmpty() ? QVariant() : QVariant(dialog.departmentId()));
    if (!insertQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"),
                              QStringLiteral("写入数据库失败：%1").arg(insertQuery.lastError().text()));
        return;
    }

    refresh();
    m_statusLabel->setText(QStringLiteral("已添加医生“%1”").arg(dialog.doctorName()));
}

void DoctorPage::editDoctor()
{
    const QString id = currentId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要修改的医生。"));
        return;
    }

    QSqlQuery query(Database::instance().database());
    query.prepare(QStringLiteral("SELECT EMPLOYEENO, NAME, IFNULL(DEPARTMENT_ID, '') "
                                 "FROM Doctor WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec() || !query.next()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("未找到该医生记录，可能已被删除，表格将刷新。"));
        refresh();
        return;
    }

    const QString employeeNo = query.value(0).toString();
    const QString name = query.value(1).toString();
    const QString departmentId = query.value(2).toString();

    DoctorEditDialog dialog(this, true);
    dialog.setDoctorData(employeeNo, name, departmentId);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery checkQuery(Database::instance().database());
    checkQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE EMPLOYEENO = ? AND ID <> ?"));
    checkQuery.addBindValue(dialog.employeeNo());
    checkQuery.addBindValue(id);
    if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("无法修改"), QStringLiteral("该工号已被其他医生使用。"));
        return;
    }

    QSqlQuery updateQuery(Database::instance().database());
    updateQuery.prepare(QStringLiteral("UPDATE Doctor SET EMPLOYEENO = ?, NAME = ?, DEPARTMENT_ID = ? "
                                       "WHERE ID = ?"));
    updateQuery.addBindValue(dialog.employeeNo());
    updateQuery.addBindValue(dialog.doctorName());
    updateQuery.addBindValue(dialog.departmentId().isEmpty() ? QVariant() : QVariant(dialog.departmentId()));
    updateQuery.addBindValue(id);
    if (!updateQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"),
                              QStringLiteral("更新数据库失败：%1").arg(updateQuery.lastError().text()));
        return;
    }

    refresh();
    m_statusLabel->setText(QStringLiteral("已保存医生“%1”的修改").arg(dialog.doctorName()));
}

void DoctorPage::removeDoctor()
{
    const QString id = currentId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要删除的医生。"));
        return;
    }

    const QModelIndex currentIndex = m_table->currentIndex();
    const QString name = m_table->model()->index(currentIndex.row(), 2).data().toString();
    if (QMessageBox::question(this, QStringLiteral("确认删除"),
                              QStringLiteral("确定要删除医生“%1”吗？").arg(name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }

    QSqlQuery deleteQuery(Database::instance().database());
    deleteQuery.prepare(QStringLiteral("DELETE FROM Doctor WHERE ID = ?"));
    deleteQuery.addBindValue(id);
    if (!deleteQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除数据库记录失败：%1").arg(deleteQuery.lastError().text()));
        return;
    }

    refresh();
    m_statusLabel->setText(QStringLiteral("已删除医生“%1”").arg(name));
}
