#ifndef WELCOMEPAGE_H
#define WELCOMEPAGE_H

#include <QWidget>

class QLabel;

class WelcomePage : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomePage(QWidget *parent = nullptr);

    void setUserName(const QString &name);

signals:
    void departmentRequested();
    void doctorRequested();
    void patientRequested();

private:
    QLabel *m_welcomeLabel;
};

#endif // WELCOMEPAGE_H
