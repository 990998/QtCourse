#ifndef DOCTOREDITDIALOG_H
#define DOCTOREDITDIALOG_H

#include <QDialog>

class QComboBox;
class QLineEdit;

class DoctorEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DoctorEditDialog(QWidget *parent = nullptr, bool editMode = false);

    void setDoctorData(const QString &employeeNo, const QString &name,
                       const QString &departmentId);

    QString employeeNo() const;
    QString doctorName() const;
    QString departmentId() const;

protected:
    void accept() override;

private:
    bool m_editMode;
    QLineEdit *m_employeeNoEdit;
    QLineEdit *m_nameEdit;
    QComboBox *m_departmentCombo;
};

#endif // DOCTOREDITDIALOG_H
