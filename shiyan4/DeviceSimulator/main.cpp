#include <QApplication>

#include "simulatorwindow.h"

int main(int argc, char *argv[])
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("DeviceSimulator"));
    app.setOrganizationName(QStringLiteral("QtCourse"));

    SimulatorWindow window;
    window.show();
    return app.exec();
}
