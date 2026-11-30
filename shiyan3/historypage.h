#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>

class QLabel;
class QSqlQueryModel;
class QTableView;

class HistoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void backRequested();

private:
    QTableView *m_table;
    QSqlQueryModel *m_model;
    QLabel *m_statusLabel;
};

#endif // HISTORYPAGE_H
