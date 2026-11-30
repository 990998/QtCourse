#include "loginpage.h"
#include "database.h"
#include "registerdialog.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
    , m_usernameEdit(nullptr)
    , m_passwordEdit(nullptr)
    , m_messageLabel(nullptr)
{
    setObjectName(QStringLiteral("page"));

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->addStretch();

    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setMinimumWidth(560);
    card->setMaximumWidth(720);

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(36, 32, 36, 32);
    cardLayout->setSpacing(12);

    QLabel *titleLabel = new QLabel(QStringLiteral("欢迎使用诊疗测试系统"), card);
    titleLabel->setObjectName(QStringLiteral("loginTitle"));
    titleLabel->setAlignment(Qt::AlignCenter);

    QLabel *subtitleLabel = new QLabel(QStringLiteral("医院诊疗系统 · 用户登录"), card);
    subtitleLabel->setObjectName(QStringLiteral("subTitle"));
    subtitleLabel->setAlignment(Qt::AlignCenter);

    QFormLayout *formLayout = new QFormLayout;
    formLayout->setLabelAlignment(Qt::AlignRight);
    formLayout->setVerticalSpacing(12);

    m_usernameEdit = new QLineEdit(card);
    m_usernameEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_usernameEdit->setText(QStringLiteral("admin"));

    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    formLayout->addRow(QStringLiteral("用户名："), m_usernameEdit);
    formLayout->addRow(QStringLiteral("密码："), m_passwordEdit);

    m_messageLabel = new QLabel(card);
    m_messageLabel->setObjectName(QStringLiteral("errorLabel"));
    m_messageLabel->setWordWrap(true);
    m_messageLabel->setMinimumHeight(20);

    QPushButton *registerButton = new QPushButton(QStringLiteral("注册"), card);
    QPushButton *loginButton = new QPushButton(QStringLiteral("登录"), card);
    loginButton->setObjectName(QStringLiteral("primaryButton"));
    loginButton->setDefault(true);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(registerButton);
    buttonLayout->addWidget(loginButton);

    QLabel *hintLabel = new QLabel(QStringLiteral("默认账号：admin / 123456"), card);
    hintLabel->setObjectName(QStringLiteral("hintLabel"));
    hintLabel->setAlignment(Qt::AlignCenter);

    cardLayout->addWidget(titleLabel);
    cardLayout->addWidget(subtitleLabel);
    cardLayout->addSpacing(8);
    cardLayout->addLayout(formLayout);
    cardLayout->addWidget(m_messageLabel);
    cardLayout->addLayout(buttonLayout);
    cardLayout->addWidget(hintLabel);

    rootLayout->addWidget(card, 0, Qt::AlignHCenter);
    rootLayout->addStretch();

    connect(loginButton, &QPushButton::clicked, this, &LoginPage::emitLoginRequest);
    connect(registerButton, &QPushButton::clicked, this, &LoginPage::openRegisterDialog);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginPage::emitLoginRequest);
    connect(m_usernameEdit, &QLineEdit::textEdited, this, [this]() { m_messageLabel->clear(); });
    connect(m_passwordEdit, &QLineEdit::textEdited, this, [this]() { m_messageLabel->clear(); });

    m_usernameEdit->setFocus();
}

void LoginPage::showError(const QString &message)
{
    m_messageLabel->setText(message);
}

void LoginPage::reset()
{
    m_passwordEdit->clear();
    m_messageLabel->clear();
    m_usernameEdit->setFocus();
}

void LoginPage::emitLoginRequest()
{
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty()) {
        showError(QStringLiteral("请输入用户名。"));
        m_usernameEdit->setFocus();
        return;
    }
    if (password.isEmpty()) {
        showError(QStringLiteral("请输入密码。"));
        m_passwordEdit->setFocus();
        return;
    }

    m_messageLabel->clear();
    emit loginRequested(username, password);
}

void LoginPage::openRegisterDialog()
{
    RegisterDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!Database::instance().registerUser(dialog.fullName(), dialog.username(), dialog.password(), &error)) {
        QMessageBox::warning(this, QStringLiteral("注册失败"), error);
        return;
    }

    m_usernameEdit->setText(dialog.username());
    m_passwordEdit->clear();
    m_passwordEdit->setFocus();
    QMessageBox::information(this, QStringLiteral("注册成功"),
                             QStringLiteral("账号“%1”创建成功，请使用新账号登录。").arg(dialog.username()));
}
