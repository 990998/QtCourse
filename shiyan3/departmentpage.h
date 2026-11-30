#ifndef DEPARTMENTPAGE_H
#define DEPARTMENTPAGE_H

#include <QWidget>

class QLabel;
class QSqlTableModel;
class QTableView;

class DepartmentPage : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void backRequested();

private slots:
    void addDepartment();
    void renameDepartment();
    void removeDepartment();

private:
    void setupModel();
    QString currentId() const;
    QString currentName() const;

    QTableView *m_table;
    QSqlTableModel *m_model;
    QLabel *m_statusLabel;
};

#endif // DEPARTMENTPAGE_H
