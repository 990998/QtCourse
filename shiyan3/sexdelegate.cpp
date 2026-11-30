#include "sexdelegate.h"

#include <QComboBox>
#include <QModelIndex>

SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)

    QComboBox *editor = new QComboBox(parent);
    editor->addItem(QStringLiteral("女"), 0);
    editor->addItem(QStringLiteral("男"), 1);
    return editor;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QComboBox *comboBox = qobject_cast<QComboBox *>(editor);
    if (!comboBox)
        return;

    const int sex = index.data(Qt::EditRole).toInt();
    comboBox->setCurrentIndex(sex == 1 ? 1 : 0);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    QComboBox *comboBox = qobject_cast<QComboBox *>(editor);
    if (!comboBox)
        return;

    model->setData(index, comboBox->currentData().toInt(), Qt::EditRole);
}

void SexDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                       const QModelIndex &index) const
{
    Q_UNUSED(index)
    editor->setGeometry(option.rect);
}

QString SexDelegate::displayText(const QVariant &value, const QLocale &locale) const
{
    bool ok = false;
    const int sex = value.toInt(&ok);
    if (ok)
        return sex == 1 ? QStringLiteral("男") : QStringLiteral("女");

    return QStyledItemDelegate::displayText(value, locale);
}
