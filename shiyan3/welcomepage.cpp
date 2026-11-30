#include "welcomepage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
    , m_welcomeLabel(nullptr)
{
    setObjectName(QStringLiteral("page"));

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(40, 36, 40, 36);
    rootLayout->addStretch();

    QLabel *titleLabel = new QLabel(QStringLiteral("欢迎"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));
    titleLabel->setAlignment(Qt::AlignCenter);

    m_welcomeLabel = new QLabel(QStringLiteral("请选择要管理的模块"), this);
    m_welcomeLabel->setObjectName(QStringLiteral("hintLabel"));
    m_welcomeLabel->setAlignment(Qt::AlignCenter);

    QPushButton *departmentButton = new QPushButton(QStringLiteral("科室管理\nDepartment"), this);
    departmentButton->setObjectName(QStringLiteral("moduleButton"));

    QPushButton *doctorButton = new QPushButton(QStringLiteral("医生管理\nDoctor"), this);
    doctorButton->setObjectName(QStringLiteral("moduleButton"));

    QPushButton *patientButton = new QPushButton(QStringLiteral("患者管理\nPatient"), this);
    patientButton->setObjectName(QStringLiteral("moduleButton"));

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->setSpacing(28);
    buttonLayout->addStretch();
    buttonLayout->addWidget(departmentButton);
    buttonLayout->addWidget(doctorButton);
    buttonLayout->addWidget(patientButton);
    buttonLayout->addStretch();

    rootLayout->addWidget(titleLabel);
    rootLayout->addWidget(m_welcomeLabel);
    rootLayout->addSpacing(36);
    rootLayout->addLayout(buttonLayout);
    rootLayout->addStretch();

    connect(departmentButton, &QPushButton::clicked, this, &WelcomePage::departmentRequested);
    connect(doctorButton, &QPushButton::clicked, this, &WelcomePage::doctorRequested);
    connect(patientButton, &QPushButton::clicked, this, &WelcomePage::patientRequested);
}

void WelcomePage::setUserName(const QString &name)
{
    m_welcomeLabel->setText(QStringLiteral("你好，%1！请选择要管理的模块").arg(name));
}
