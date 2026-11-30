#ifndef PATIENTEDITDIALOG_H
#define PATIENTEDITDIALOG_H

#include <QDialog>
#include <QVariantMap>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLineEdit;

class PatientEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PatientEditDialog(QWidget *parent = nullptr, bool editMode = false);

    void setPatientData(const QVariantMap &data);

    QString patientId() const;
    QString name() const;
    QString idCard() const;
    int sex() const;
    QString dateOfBirth() const;
    double height() const;
    double weight() const;
    QString mobilePhone() const;

protected:
    void accept() override;

private:
    bool m_editMode;
    QLineEdit *m_idEdit;
    QLineEdit *m_nameEdit;
    QLineEdit *m_idCardEdit;
    QComboBox *m_sexCombo;
    QDateEdit *m_dobEdit;
    QDoubleSpinBox *m_heightSpin;
    QDoubleSpinBox *m_weightSpin;
    QLineEdit *m_mobileEdit;
};

#endif // PATIENTEDITDIALOG_H
