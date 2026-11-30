#include "doctoreditdialog.h"
#include "database.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QVBoxLayout>

DoctorEditDialog::DoctorEditDialog(QWidget *parent, bool editMode)
    : QDialog(parent)
    , m_editMode(editMode)
    , m_employeeNoEdit(nullptr)
    , m_nameEdit(nullptr)
    , m_departmentCombo(nullptr)
{
    setWindowTitle(editMode ? QStringLiteral("编辑医生信息") : QStringLiteral("添加医生信息"));
    setModal(true);
    setMinimumWidth(540);

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 20, 24, 20);
    rootLayout->setSpacing(12);

    QLabel *titleLabel = new QLabel(editMode ? QStringLiteral("编辑医生信息") : QStringLiteral("添加医生信息"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    QFormLayout *formLayout = new QFormLayout;
    formLayout->setLabelAlignment(Qt::AlignRight);
    formLayout->setVerticalSpacing(10);

    m_employeeNoEdit = new QLineEdit(this);
    m_employeeNoEdit->setPlaceholderText(QStringLiteral("如 E1003"));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("医生姓名"));

    m_departmentCombo = new QComboBox(this);
    m_departmentCombo->addItem(QStringLiteral("未分配"), QString());

    QSqlQuery query(Database::instance().database());
    if (query.exec(QStringLiteral("SELECT ID, NAME FROM Department ORDER BY NAME"))) {
        while (query.next())
            m_departmentCombo->addItem(query.value(1).toString(), query.value(0).toString());
    }

    formLayout->addRow(QStringLiteral("工号："), m_employeeNoEdit);
    formLayout->addRow(QStringLiteral("姓名："), m_nameEdit);
    formLayout->addRow(QStringLiteral("科室："), m_departmentCombo);

    QPushButton *cancelButton = new QPushButton(QStringLiteral("取消"), this);
    QPushButton *saveButton = new QPushButton(QStringLiteral("保存"), this);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
    saveButton->setDefault(true);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(saveButton);

    rootLayout->addWidget(titleLabel);
    rootLayout->addLayout(formLayout);
    rootLayout->addLayout(buttonLayout);

    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveButton, &QPushButton::clicked, this, &DoctorEditDialog::accept);
}

void DoctorEditDialog::setDoctorData(const QString &employeeNo, const QString &name,
                                     const QString &departmentId)
{
    m_employeeNoEdit->setText(employeeNo);
    m_nameEdit->setText(name);
    const int index = m_departmentCombo->findData(departmentId);
    m_departmentCombo->setCurrentIndex(index >= 0 ? index : 0);
}

QString DoctorEditDialog::employeeNo() const
{
    return m_employeeNoEdit->text().trimmed();
}

QString DoctorEditDialog::doctorName() const
{
    return m_nameEdit->text().trimmed();
}

QString DoctorEditDialog::departmentId() const
{
    return m_departmentCombo->currentData().toString();
}

void DoctorEditDialog::accept()
{
    if (employeeNo().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("医生工号不能为空。"));
        m_employeeNoEdit->setFocus();
        return;
    }
    if (doctorName().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("医生姓名不能为空。"));
        m_nameEdit->setFocus();
        return;
    }

    QDialog::accept();
}
