#ifndef DOCTORPAGE_H
#define DOCTORPAGE_H

#include <QWidget>

class QLabel;
class QSqlQueryModel;
class QTableView;

class DoctorPage : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void backRequested();

private slots:
    void addDoctor();
    void editDoctor();
    void removeDoctor();

private:
    void setupModel();
    QString currentId() const;
    QString currentEmployeeNo() const;

    QTableView *m_table;
    QSqlQueryModel *m_model;
    QLabel *m_statusLabel;
};

#endif // DOCTORPAGE_H
