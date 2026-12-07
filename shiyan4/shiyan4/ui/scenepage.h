#ifndef SCENEPAGE_H
#define SCENEPAGE_H

#include "core/scenemodel.h"

#include <QList>
#include <QWidget>

class QLabel;
class QPushButton;
class DataService;
class DeviceManager;
class SceneRunner;

// 场景联动页：三个场景卡片 + 一键执行。
class ScenePage : public QWidget
{
    Q_OBJECT
public:
    ScenePage(SceneRunner *runner, DataService *data, DeviceManager *manager,
              QWidget *parent = nullptr);

private:
    void buildUi();
    void runScene(const Scene &scene);
    QString actionPreview(const Scene &scene) const;

    SceneRunner *m_runner;
    DataService *m_data;
    DeviceManager *m_manager;
    QList<QPushButton *> m_runButtons;
    QLabel *m_lastResult;
};

#endif // SCENEPAGE_H
