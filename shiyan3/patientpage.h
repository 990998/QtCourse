#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QSqlDatabase>
#include <QSqlTableModel>
#include <QWidget>

class QAbstractItemModel;
class QLabel;
class QLineEdit;
class QModelIndex;
class QSqlQueryModel;
class QTableView;

class PatientTableModel : public QSqlTableModel
{
public:
    PatientTableModel(QObject *parent, const QSqlDatabase &db);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
};

class PatientPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientPage(QWidget *parent = nullptr);

    void setCurrentUser(const QString &userId);
    void refresh();

signals:
    void backRequested();

private slots:
    void doSearch();
    void showAllPatients();
    void addPatient();
    void modifyPatient();
    void removePatient();
    void handleDoubleClick(const QModelIndex &index);

private:
    void setupModel();
    void configureView();
    void applyHeaders(QAbstractItemModel *model);
    void reloadAfterChange(const QString &message);
    QString currentPatientId() const;
    QString currentPatientName() const;

    QString m_userId;
    QLineEdit *m_searchEdit;
    QLabel *m_statusLabel;
    QTableView *m_table;
    PatientTableModel *m_model;
    QSqlQueryModel *m_searchModel;
    bool m_searchMode;
};

#endif // PATIENTPAGE_H
