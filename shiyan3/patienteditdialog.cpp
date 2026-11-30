#include "patienteditdialog.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

PatientEditDialog::PatientEditDialog(QWidget *parent, bool editMode)
    : QDialog(parent)
    , m_editMode(editMode)
    , m_idEdit(nullptr)
    , m_nameEdit(nullptr)
    , m_idCardEdit(nullptr)
    , m_sexCombo(nullptr)
    , m_dobEdit(nullptr)
    , m_heightSpin(nullptr)
    , m_weightSpin(nullptr)
    , m_mobileEdit(nullptr)
{
    setWindowTitle(editMode ? QStringLiteral("编辑患者信息") : QStringLiteral("添加患者信息"));
    setModal(true);
    setMinimumWidth(560);

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 20, 24, 20);
    rootLayout->setSpacing(12);

    QLabel *titleLabel = new QLabel(editMode ? QStringLiteral("编辑患者信息") : QStringLiteral("添加患者信息"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    QFormLayout *formLayout = new QFormLayout;
    formLayout->setLabelAlignment(Qt::AlignRight);
    formLayout->setVerticalSpacing(10);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setPlaceholderText(QStringLiteral("留空则自动生成"));
    m_idEdit->setReadOnly(editMode);
    if (editMode)
        m_idEdit->setEnabled(false);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("必填"));

    m_idCardEdit = new QLineEdit(this);
    m_idCardEdit->setPlaceholderText(QStringLiteral("如 441900199001011234"));

    m_sexCombo = new QComboBox(this);
    m_sexCombo->addItem(QStringLiteral("女"), 0);
    m_sexCombo->addItem(QStringLiteral("男"), 1);

    m_dobEdit = new QDateEdit(QDate(2000, 1, 1), this);
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setRange(0.0, 300.0);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setRange(0.0, 500.0);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    m_mobileEdit = new QLineEdit(this);
    m_mobileEdit->setPlaceholderText(QStringLiteral("11 位手机号，必填"));

    formLayout->addRow(QStringLiteral("编号："), m_idEdit);
    formLayout->addRow(QStringLiteral("姓名："), m_nameEdit);
    formLayout->addRow(QStringLiteral("身份证："), m_idCardEdit);
    formLayout->addRow(QStringLiteral("性别："), m_sexCombo);
    formLayout->addRow(QStringLiteral("出生日期："), m_dobEdit);
    formLayout->addRow(QStringLiteral("身高："), m_heightSpin);
    formLayout->addRow(QStringLiteral("体重："), m_weightSpin);
    formLayout->addRow(QStringLiteral("手机号："), m_mobileEdit);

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
    connect(saveButton, &QPushButton::clicked, this, &PatientEditDialog::accept);
}

void PatientEditDialog::setPatientData(const QVariantMap &data)
{
    m_idEdit->setText(data.value(QStringLiteral("ID")).toString());
    m_nameEdit->setText(data.value(QStringLiteral("NAME")).toString());
    m_idCardEdit->setText(data.value(QStringLiteral("ID_CARD")).toString());
    m_sexCombo->setCurrentIndex(data.value(QStringLiteral("SEX")).toInt() == 1 ? 1 : 0);

    const QDate dob = QDate::fromString(data.value(QStringLiteral("DOB")).toString(),
                                        QStringLiteral("yyyy-MM-dd"));
    if (dob.isValid())
        m_dobEdit->setDate(dob);

    m_heightSpin->setValue(data.value(QStringLiteral("HEIGHT")).toDouble());
    m_weightSpin->setValue(data.value(QStringLiteral("WEIGHT")).toDouble());
    m_mobileEdit->setText(data.value(QStringLiteral("MOBILEPHONE")).toString());
}

QString PatientEditDialog::patientId() const
{
    return m_idEdit->text().trimmed();
}

QString PatientEditDialog::name() const
{
    return m_nameEdit->text().trimmed();
}

QString PatientEditDialog::idCard() const
{
    return m_idCardEdit->text().trimmed();
}

int PatientEditDialog::sex() const
{
    return m_sexCombo->currentData().toInt();
}

QString PatientEditDialog::dateOfBirth() const
{
    return m_dobEdit->date().toString(QStringLiteral("yyyy-MM-dd"));
}

double PatientEditDialog::height() const
{
    return m_heightSpin->value();
}

double PatientEditDialog::weight() const
{
    return m_weightSpin->value();
}

QString PatientEditDialog::mobilePhone() const
{
    return m_mobileEdit->text().trimmed();
}

void PatientEditDialog::accept()
{
    if (name().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("患者姓名不能为空。"));
        m_nameEdit->setFocus();
        return;
    }
    if (idCard().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("身份证号不能为空。"));
        m_idCardEdit->setFocus();
        return;
    }
    if (idCard().size() < 6) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("身份证号至少需要 6 位。"));
        m_idCardEdit->setFocus();
        m_idCardEdit->selectAll();
        return;
    }
    if (mobilePhone().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("手机号不能为空。"));
        m_mobileEdit->setFocus();
        return;
    }
    const QRegularExpression mobilePattern(QStringLiteral("^\\d{11}$"));
    if (!mobilePattern.match(mobilePhone()).hasMatch()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("手机号必须为 11 位数字。"));
        m_mobileEdit->setFocus();
        m_mobileEdit->selectAll();
        return;
    }

    QDialog::accept();
}
