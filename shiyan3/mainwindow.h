#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QCloseEvent;
class QLabel;
class QStackedWidget;
class LoginPage;
class WelcomePage;
class PatientPage;
class DepartmentPage;
class DoctorPage;
class HistoryPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void handleLogin(const QString &username, const QString &password);
    void showPatientPage();
    void showDepartmentPage();
    void showDoctorPage();
    void showHistoryPage();
    void logout();

private:
    void buildUi();
    void buildToolBar();
    void connectPages();
    void showPage(QWidget *page, const QString &title);

    QStackedWidget *m_stack;
    LoginPage *m_loginPage;
    WelcomePage *m_welcomePage;
    PatientPage *m_patientPage;
    DepartmentPage *m_departmentPage;
    DoctorPage *m_doctorPage;
    HistoryPage *m_historyPage;
    QLabel *m_userLabel;
    QString m_userId;
    QString m_userName;
};

#endif // MAINWINDOW_H
