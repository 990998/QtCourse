#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;

class LoginPage : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);

    void showError(const QString &message);
    void reset();

signals:
    void loginRequested(const QString &username, const QString &password);

private slots:
    void emitLoginRequest();
    void openRegisterDialog();

private:
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QLabel *m_messageLabel;
};

#endif // LOGINPAGE_H
