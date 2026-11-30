#include "registerdialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

RegisterDialog::RegisterDialog(QWidget *parent)
    : QDialog(parent)
    , m_fullNameEdit(nullptr)
    , m_usernameEdit(nullptr)
    , m_passwordEdit(nullptr)
    , m_confirmEdit(nullptr)
{
    setWindowTitle(QStringLiteral("注册新账号"));
    setModal(true);
    setMinimumWidth(520);

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 20, 24, 20);
    rootLayout->setSpacing(12);

    QLabel *titleLabel = new QLabel(QStringLiteral("创建系统账号"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    QFormLayout *formLayout = new QFormLayout;
    formLayout->setLabelAlignment(Qt::AlignRight);
    formLayout->setVerticalSpacing(10);

    m_fullNameEdit = new QLineEdit(this);
    m_fullNameEdit->setPlaceholderText(QStringLiteral("请输入真实姓名"));

    m_usernameEdit = new QLineEdit(this);
    m_usernameEdit->setPlaceholderText(QStringLiteral("用于登录，不能包含空格"));

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(QStringLiteral("至少 3 位"));

    m_confirmEdit = new QLineEdit(this);
    m_confirmEdit->setEchoMode(QLineEdit::Password);
    m_confirmEdit->setPlaceholderText(QStringLiteral("请再次输入密码"));

    formLayout->addRow(QStringLiteral("姓名："), m_fullNameEdit);
    formLayout->addRow(QStringLiteral("用户名："), m_usernameEdit);
    formLayout->addRow(QStringLiteral("密码："), m_passwordEdit);
    formLayout->addRow(QStringLiteral("确认密码："), m_confirmEdit);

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
    connect(saveButton, &QPushButton::clicked, this, &RegisterDialog::accept);
}

QString RegisterDialog::fullName() const
{
    return m_fullNameEdit->text().trimmed();
}

QString RegisterDialog::username() const
{
    return m_usernameEdit->text().trimmed();
}

QString RegisterDialog::password() const
{
    return m_passwordEdit->text();
}

void RegisterDialog::accept()
{
    if (fullName().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入姓名。"));
        m_fullNameEdit->setFocus();
        return;
    }
    if (username().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入用户名。"));
        m_usernameEdit->setFocus();
        return;
    }
    if (username().contains(QLatin1Char(' '))) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("用户名不能包含空格。"));
        m_usernameEdit->setFocus();
        return;
    }
    if (password().size() < 3) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("密码长度至少为 3 位。"));
        m_passwordEdit->setFocus();
        return;
    }
    if (password() != m_confirmEdit->text()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("两次输入的密码不一致。"));
        m_confirmEdit->setFocus();
        m_confirmEdit->selectAll();
        return;
    }

    QDialog::accept();
}
