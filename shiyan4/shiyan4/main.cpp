#include <QApplication>

#include "ui/mainwindow.h"

int main(int argc, char *argv[])
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("SmartHome"));
    app.setOrganizationName(QStringLiteral("QtCourse"));

    MainWindow window;
    window.show();
    return app.exec();
}
