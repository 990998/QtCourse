#ifndef SCENEPROGRESSDIALOG_H
#define SCENEPROGRESSDIALOG_H

#include "core/scenemodel.h"

#include <QDialog>
#include <QList>
#include <QVector>

class QLabel;
class QPushButton;
class DeviceManager;

// 场景执行进度：每个动作一行，显示等待/下发/应答/成功/失败。
class SceneProgressDialog : public QDialog
{
    Q_OBJECT
public:
    SceneProgressDialog(const QString &sceneName, const QList<SceneAction> &actions,
                        DeviceManager *manager, QWidget *parent = nullptr);

public slots:
    void updateAction(int index, const QString &deviceId, const QString &command,
                      int status, const QString &message);
    void finish(const QString &summary, int successCount, int failCount);

private:
    struct Row {
        QLabel *name = nullptr;
        QLabel *status = nullptr;
        QLabel *detail = nullptr;
    };

    QVector<Row> m_rows;
    QLabel *m_summary;
    QPushButton *m_close;
    DeviceManager *m_manager;
};

#endif // SCENEPROGRESSDIALOG_H
