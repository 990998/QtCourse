#include "mainwindow.h"
#include "database.h"
#include "departmentpage.h"
#include "doctorpage.h"
#include "historypage.h"
#include "loginpage.h"
#include "patientpage.h"
#include "studentinfo.h"
#include "welcomepage.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QLabel>
#include <QMessageBox>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QTimer>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_stack(nullptr)
    , m_loginPage(nullptr)
    , m_welcomePage(nullptr)
    , m_patientPage(nullptr)
    , m_departmentPage(nullptr)
    , m_doctorPage(nullptr)
    , m_historyPage(nullptr)
    , m_userLabel(nullptr)
{
    setWindowTitle(QStringLiteral("医院诊疗系统 - 登录"));
    setMinimumSize(1280, 800);
    resize(1440, 900);

    QString error;
    if (!Database::instance().open(&error)) {
        QMessageBox::critical(this, QStringLiteral("数据库连接失败"),
                              QStringLiteral("无法连接 MySQL 数据库：\n%1\n\n"
                                             "请确认 MySQL 服务已启动、Qt 的 MySQL 驱动（qmysql）可用，"
                                             "并检查 dbconfig.h 中的主机、端口、用户名和密码。")
                                      .arg(error));
        QTimer::singleShot(0, qApp, &QCoreApplication::quit);
        return;
    }

    buildUi();
    buildToolBar();
    connectPages();

    showPage(m_loginPage, QStringLiteral("登录"));
}

MainWindow::~MainWindow()
{
}

void MainWindow::buildUi()
{
    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    m_loginPage = new LoginPage(m_stack);
    m_welcomePage = new WelcomePage(m_stack);
    m_patientPage = new PatientPage(m_stack);
    m_departmentPage = new DepartmentPage(m_stack);
    m_doctorPage = new DoctorPage(m_stack);
    m_historyPage = new HistoryPage(m_stack);

    m_stack->addWidget(m_loginPage);
    m_stack->addWidget(m_welcomePage);
    m_stack->addWidget(m_patientPage);
    m_stack->addWidget(m_departmentPage);
    m_stack->addWidget(m_doctorPage);
    m_stack->addWidget(m_historyPage);
}

void MainWindow::buildToolBar()
{
    QToolBar *toolBar = addToolBar(QStringLiteral("主工具栏"));
    toolBar->setObjectName(QStringLiteral("mainToolBar"));
    toolBar->setMovable(false);
    toolBar->setFloatable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    QLabel *studentLabel = new QLabel(StudentInfo::displayText(), toolBar);
    studentLabel->setObjectName(QStringLiteral("toolbarStudent"));
    toolBar->addWidget(studentLabel);

    QWidget *spacer = new QWidget(toolBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolBar->addWidget(spacer);

    m_userLabel = new QLabel(QStringLiteral("未登录"), toolBar);
    m_userLabel->setObjectName(QStringLiteral("toolbarUser"));
    toolBar->addWidget(m_userLabel);

    toolBar->addSeparator();
    QAction *historyAction = toolBar->addAction(QStringLiteral("操作记录"));
    QAction *logoutAction = toolBar->addAction(QStringLiteral("注销"));
    QAction *exitAction = toolBar->addAction(QStringLiteral("退出"));

    connect(historyAction, &QAction::triggered, this, &MainWindow::showHistoryPage);
    connect(logoutAction, &QAction::triggered, this, &MainWindow::logout);
    connect(exitAction, &QAction::triggered, this, [this]() { close(); });
}

void MainWindow::connectPages()
{
    connect(m_loginPage, &LoginPage::loginRequested, this, &MainWindow::handleLogin);

    connect(m_welcomePage, &WelcomePage::departmentRequested, this, &MainWindow::showDepartmentPage);
    connect(m_welcomePage, &WelcomePage::doctorRequested, this, &MainWindow::showDoctorPage);
    connect(m_welcomePage, &WelcomePage::patientRequested, this, &MainWindow::showPatientPage);

    connect(m_patientPage, &PatientPage::backRequested, this, [this]() {
        showPage(m_welcomePage, QStringLiteral("欢迎"));
    });
    connect(m_departmentPage, &DepartmentPage::backRequested, this, [this]() {
        showPage(m_welcomePage, QStringLiteral("欢迎"));
    });
    connect(m_doctorPage, &DoctorPage::backRequested, this, [this]() {
        showPage(m_welcomePage, QStringLiteral("欢迎"));
    });
    connect(m_historyPage, &HistoryPage::backRequested, this, [this]() {
        showPage(m_welcomePage, QStringLiteral("欢迎"));
    });
}

void MainWindow::handleLogin(const QString &username, const QString &password)
{
    QString userId;
    QString fullName;
    if (!Database::instance().login(username, password, &userId, &fullName)) {
        m_loginPage->showError(QStringLiteral("用户名或密码错误，请重试。"));
        return;
    }

    m_userId = userId;
    m_userName = fullName;
    Database::instance().logEvent(m_userId, QStringLiteral("登录系统"));
    m_userLabel->setText(QStringLiteral("当前用户：%1").arg(fullName));
    m_welcomePage->setUserName(fullName);
    m_loginPage->reset();
    showPage(m_welcomePage, QStringLiteral("欢迎"));
}

void MainWindow::showPatientPage()
{
    if (m_userId.isEmpty()) {
        showPage(m_loginPage, QStringLiteral("登录"));
        return;
    }
    m_patientPage->setCurrentUser(m_userId);
    m_patientPage->refresh();
    showPage(m_patientPage, QStringLiteral("患者管理"));
}

void MainWindow::showDepartmentPage()
{
    if (m_userId.isEmpty()) {
        showPage(m_loginPage, QStringLiteral("登录"));
        return;
    }
    m_departmentPage->refresh();
    showPage(m_departmentPage, QStringLiteral("科室管理"));
}

void MainWindow::showDoctorPage()
{
    if (m_userId.isEmpty()) {
        showPage(m_loginPage, QStringLiteral("登录"));
        return;
    }
    m_doctorPage->refresh();
    showPage(m_doctorPage, QStringLiteral("医生管理"));
}

void MainWindow::showHistoryPage()
{
    if (m_userId.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先登录后再查看操作记录。"));
        return;
    }
    m_historyPage->refresh();
    showPage(m_historyPage, QStringLiteral("操作记录"));
}

void MainWindow::logout()
{
    if (m_userId.isEmpty()) {
        showPage(m_loginPage, QStringLiteral("登录"));
        return;
    }

    Database::instance().logEvent(m_userId, QStringLiteral("注销登录"));
    m_userId.clear();
    m_userName.clear();
    m_userLabel->setText(QStringLiteral("未登录"));
    m_loginPage->reset();
    showPage(m_loginPage, QStringLiteral("登录"));
}

void MainWindow::showPage(QWidget *page, const QString &title)
{
    if (!page || !m_stack)
        return;

    m_stack->setCurrentWidget(page);
    setWindowTitle(QStringLiteral("医院诊疗系统 - %1").arg(title));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_userId.isEmpty())
        Database::instance().logEvent(m_userId, QStringLiteral("退出系统"));

    QMainWindow::closeEvent(event);
}
