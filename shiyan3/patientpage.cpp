#include "patientpage.h"
#include "database.h"
#include "patienteditdialog.h"
#include "sexdelegate.h"

#include <QAbstractItemModel>
#include <QDate>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>

namespace
{
int calculateAge(const QString &dob)
{
    const QDate birthDate = QDate::fromString(dob, QStringLiteral("yyyy-MM-dd"));
    if (!birthDate.isValid())
        return 0;

    const QDate today = QDate::currentDate();
    int age = today.year() - birthDate.year();
    if (today.month() < birthDate.month()
        || (today.month() == birthDate.month() && today.day() < birthDate.day())) {
        --age;
    }
    return qMax(0, age);
}
}

PatientTableModel::PatientTableModel(QObject *parent, const QSqlDatabase &db)
    : QSqlTableModel(parent, db)
{
}

QVariant PatientTableModel::data(const QModelIndex &index, int role) const
{
    const QVariant value = QSqlTableModel::data(index, role);
    if (index.column() == 9 && role == Qt::DisplayRole)
        return value.toString().left(10);
    return value;
}

Qt::ItemFlags PatientTableModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags itemFlags = QSqlTableModel::flags(index);
    if (index.column() == 3)
        itemFlags |= Qt::ItemIsEditable;
    else
        itemFlags &= ~Qt::ItemIsEditable;
    return itemFlags;
}

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
    , m_searchEdit(nullptr)
    , m_statusLabel(nullptr)
    , m_table(nullptr)
    , m_model(nullptr)
    , m_searchModel(nullptr)
    , m_searchMode(false)
{
    setObjectName(QStringLiteral("page"));

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 16, 20, 16);
    rootLayout->setSpacing(12);

    QHBoxLayout *titleLayout = new QHBoxLayout;
    QPushButton *backButton = new QPushButton(QStringLiteral("← 返回"), this);
    backButton->setObjectName(QStringLiteral("linkButton"));
    QLabel *titleLabel = new QLabel(QStringLiteral("患者管理"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    titleLayout->addWidget(backButton);
    titleLayout->addSpacing(8);
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();

    QHBoxLayout *toolLayout = new QHBoxLayout;
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("编号 / 姓名 / 身份证 / 手机号"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(520);

    QPushButton *searchButton = new QPushButton(QStringLiteral("查找"), this);
    searchButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *showAllButton = new QPushButton(QStringLiteral("显示全部"), this);
    QPushButton *addButton = new QPushButton(QStringLiteral("添加"), this);
    QPushButton *modifyButton = new QPushButton(QStringLiteral("修改"), this);
    QPushButton *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("dangerButton"));

    toolLayout->addWidget(m_searchEdit);
    toolLayout->addWidget(searchButton);
    toolLayout->addWidget(showAllButton);
    toolLayout->addStretch();
    toolLayout->addWidget(addButton);
    toolLayout->addWidget(modifyButton);
    toolLayout->addWidget(deleteButton);

    m_table = new QTableView(this);
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("hintLabel"));

    rootLayout->addLayout(titleLayout);
    rootLayout->addLayout(toolLayout);
    rootLayout->addWidget(m_table, 1);
    rootLayout->addWidget(m_statusLabel);

    setupModel();

    connect(backButton, &QPushButton::clicked, this, &PatientPage::backRequested);
    connect(searchButton, &QPushButton::clicked, this, &PatientPage::doSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientPage::doSearch);
    connect(showAllButton, &QPushButton::clicked, this, &PatientPage::showAllPatients);
    connect(addButton, &QPushButton::clicked, this, &PatientPage::addPatient);
    connect(modifyButton, &QPushButton::clicked, this, &PatientPage::modifyPatient);
    connect(deleteButton, &QPushButton::clicked, this, &PatientPage::removePatient);
    connect(m_table, &QTableView::doubleClicked, this, &PatientPage::handleDoubleClick);
}

void PatientPage::setCurrentUser(const QString &userId)
{
    m_userId = userId;
}

void PatientPage::refresh()
{
    if (m_searchMode)
        doSearch();
    else
        showAllPatients();
}

void PatientPage::setupModel()
{
    m_model = new PatientTableModel(this, Database::instance().database());
    m_model->setTable(QStringLiteral("Patient"));
    m_model->setEditStrategy(QSqlTableModel::OnRowChange);
    m_model->setSort(9, Qt::DescendingOrder);

    if (!m_model->select()) {
        m_statusLabel->setText(QStringLiteral("读取患者数据失败：%1").arg(m_model->lastError().text()));
    }

    m_table->setModel(m_model);
    m_table->setItemDelegateForColumn(3, new SexDelegate(this));
    configureView();
    applyHeaders(m_model);
    m_statusLabel->setText(QStringLiteral("共 %1 条记录").arg(m_model->rowCount()));
}

void PatientPage::configureView()
{
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::DoubleClicked
                             | QAbstractItemView::SelectedClicked
                             | QAbstractItemView::EditKeyPressed);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(48);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    if (!m_table->model())
        return;

    m_table->setColumnWidth(0, 120);
    m_table->setColumnWidth(1, 300);
    m_table->setColumnWidth(2, 130);
    m_table->setColumnWidth(3, 70);
    m_table->setColumnWidth(4, 160);
    m_table->setColumnWidth(5, 130);
    m_table->setColumnWidth(6, 130);
    m_table->setColumnWidth(7, 190);
    m_table->setColumnWidth(8, 70);
    m_table->setColumnHidden(0, true);
}

void PatientPage::applyHeaders(QAbstractItemModel *model)
{
    if (!model)
        return;

    const QStringList headers = {
        QStringLiteral("编号"),
        QStringLiteral("身份证"),
        QStringLiteral("姓名"),
        QStringLiteral("性别"),
        QStringLiteral("出生日期"),
        QStringLiteral("身高(cm)"),
        QStringLiteral("体重(kg)"),
        QStringLiteral("手机号"),
        QStringLiteral("年龄"),
        QStringLiteral("创建日期")
    };

    for (int i = 0; i < headers.size(); ++i)
        model->setHeaderData(i, Qt::Horizontal, headers.at(i));
}

void PatientPage::doSearch()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        showAllPatients();
        return;
    }

    QSqlQuery query(Database::instance().database());
    query.prepare(QStringLiteral("SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                                 "MOBILEPHONE, AGE, substr(CREATEDTIMESTAMP, 1, 10) AS CREATEDTIMESTAMP "
                                 "FROM Patient "
                                 "WHERE ID LIKE ? OR ID_CARD LIKE ? OR NAME LIKE ? OR MOBILEPHONE LIKE ? "
                                 "ORDER BY CREATEDTIMESTAMP DESC"));

    const QString pattern = QStringLiteral("%%1%").arg(keyword);
    for (int i = 0; i < 4; ++i)
        query.addBindValue(pattern);

    if (!query.exec()) {
        m_statusLabel->setText(QStringLiteral("查询失败：%1").arg(query.lastError().text()));
        return;
    }

    if (!m_searchModel)
        m_searchModel = new QSqlQueryModel(this);

    m_searchModel->setQuery(query);
    while (m_searchModel->canFetchMore())
        m_searchModel->fetchMore();
    m_searchMode = true;
    m_table->setModel(m_searchModel);
    configureView();
    applyHeaders(m_searchModel);

    const int count = m_searchModel->rowCount();
    if (count == 0) {
        m_statusLabel->setText(QStringLiteral("未找到与“%1”匹配的记录，请尝试其他关键字。").arg(keyword));
    } else {
        m_statusLabel->setText(QStringLiteral("查询到 %1 条记录").arg(count));
    }
}

void PatientPage::showAllPatients()
{
    m_searchMode = false;
    if (!m_model->select()) {
        m_statusLabel->setText(QStringLiteral("读取患者数据失败：%1").arg(m_model->lastError().text()));
        return;
    }

    m_table->setModel(m_model);
    configureView();
    applyHeaders(m_model);
    m_statusLabel->setText(QStringLiteral("共 %1 条记录").arg(m_model->rowCount()));
}

QString PatientPage::currentPatientId() const
{
    const QModelIndex currentIndex = m_table->currentIndex();
    if (!currentIndex.isValid() || !m_table->model())
        return QString();

    return m_table->model()->index(currentIndex.row(), 0).data().toString();
}

QString PatientPage::currentPatientName() const
{
    const QModelIndex currentIndex = m_table->currentIndex();
    if (!currentIndex.isValid() || !m_table->model())
        return QString();

    return m_table->model()->index(currentIndex.row(), 2).data().toString();
}

void PatientPage::addPatient()
{
    PatientEditDialog dialog(this, false);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QString id = dialog.patientId().isEmpty() ? Database::newId() : dialog.patientId();

    QSqlQuery checkQuery(Database::instance().database());
    checkQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ? OR ID_CARD = ?"));
    checkQuery.addBindValue(id);
    checkQuery.addBindValue(dialog.idCard());
    if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("无法添加"),
                             QStringLiteral("患者编号或身份证号已存在，请检查后重试。"));
        return;
    }

    QSqlQuery insertQuery(Database::instance().database());
    insertQuery.prepare(QStringLiteral("INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                                       "MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
                                       "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, datetime('now', 'localtime'))"));
    insertQuery.addBindValue(id);
    insertQuery.addBindValue(dialog.idCard());
    insertQuery.addBindValue(dialog.name());
    insertQuery.addBindValue(dialog.sex());
    insertQuery.addBindValue(dialog.dateOfBirth());
    insertQuery.addBindValue(dialog.height());
    insertQuery.addBindValue(dialog.weight());
    insertQuery.addBindValue(dialog.mobilePhone());
    insertQuery.addBindValue(calculateAge(dialog.dateOfBirth()));

    if (!insertQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"),
                              QStringLiteral("写入数据库失败：%1").arg(insertQuery.lastError().text()));
        return;
    }

    Database::instance().logEvent(m_userId,
                                  QStringLiteral("新增患者：%1（编号 %2）").arg(dialog.name(), id));
    reloadAfterChange(QStringLiteral("已添加患者“%1”").arg(dialog.name()));
}

void PatientPage::modifyPatient()
{
    const QString id = currentPatientId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要修改的患者记录。"));
        return;
    }

    QSqlQuery query(Database::instance().database());
    query.prepare(QStringLiteral("SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                                 "MOBILEPHONE, AGE, CREATEDTIMESTAMP "
                                 "FROM Patient WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec() || !query.next()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("未找到该患者记录，可能已被删除，表格将刷新。"));
        refresh();
        return;
    }

    QVariantMap data;
    data.insert(QStringLiteral("ID"), query.value(0));
    data.insert(QStringLiteral("ID_CARD"), query.value(1));
    data.insert(QStringLiteral("NAME"), query.value(2));
    data.insert(QStringLiteral("SEX"), query.value(3));
    data.insert(QStringLiteral("DOB"), query.value(4));
    data.insert(QStringLiteral("HEIGHT"), query.value(5));
    data.insert(QStringLiteral("WEIGHT"), query.value(6));
    data.insert(QStringLiteral("MOBILEPHONE"), query.value(7));

    PatientEditDialog dialog(this, true);
    dialog.setPatientData(data);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery checkQuery(Database::instance().database());
    checkQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?"));
    checkQuery.addBindValue(dialog.idCard());
    checkQuery.addBindValue(id);
    if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("无法修改"),
                             QStringLiteral("身份证号已被其他患者使用，请检查后重试。"));
        return;
    }

    QSqlQuery updateQuery(Database::instance().database());
    updateQuery.prepare(QStringLiteral("UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, DOB = ?, "
                                       "HEIGHT = ?, WEIGHT = ?, MOBILEPHONE = ?, AGE = ? WHERE ID = ?"));
    updateQuery.addBindValue(dialog.idCard());
    updateQuery.addBindValue(dialog.name());
    updateQuery.addBindValue(dialog.sex());
    updateQuery.addBindValue(dialog.dateOfBirth());
    updateQuery.addBindValue(dialog.height());
    updateQuery.addBindValue(dialog.weight());
    updateQuery.addBindValue(dialog.mobilePhone());
    updateQuery.addBindValue(calculateAge(dialog.dateOfBirth()));
    updateQuery.addBindValue(id);

    if (!updateQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"),
                              QStringLiteral("更新数据库失败：%1").arg(updateQuery.lastError().text()));
        return;
    }

    Database::instance().logEvent(m_userId,
                                  QStringLiteral("修改患者：%1（编号 %2）").arg(dialog.name(), id));
    reloadAfterChange(QStringLiteral("已保存患者“%1”的修改").arg(dialog.name()));
}

void PatientPage::removePatient()
{
    const QString id = currentPatientId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择要删除的患者记录。"));
        return;
    }

    const QString patientName = currentPatientName();
    const QMessageBox::StandardButton result =
            QMessageBox::question(this, QStringLiteral("确认删除"),
                                  QStringLiteral("确定要删除患者“%1”（编号 %2）吗？\n此操作不可撤销。")
                                          .arg(patientName, id),
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (result != QMessageBox::Yes)
        return;

    QSqlQuery deleteQuery(Database::instance().database());
    deleteQuery.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    deleteQuery.addBindValue(id);

    if (!deleteQuery.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除数据库记录失败：%1").arg(deleteQuery.lastError().text()));
        return;
    }

    Database::instance().logEvent(m_userId,
                                  QStringLiteral("删除患者：%1（编号 %2）").arg(patientName, id));
    reloadAfterChange(QStringLiteral("已删除患者“%1”").arg(patientName));
}

void PatientPage::handleDoubleClick(const QModelIndex &index)
{
    if (index.isValid() && index.column() == 3)
        return;
    modifyPatient();
}

void PatientPage::reloadAfterChange(const QString &message)
{
    if (m_searchMode)
        doSearch();
    else
        showAllPatients();

    if (m_table->model()) {
        m_statusLabel->setText(QStringLiteral("%1；当前显示 %2 条记录")
                                       .arg(message)
                                       .arg(m_table->model()->rowCount()));
    }
}
