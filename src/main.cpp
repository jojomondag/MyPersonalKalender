#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("My Personal Kalender");
    app.setApplicationVersion("1.0");

    MainWindow window;
    window.showMaximized();

    return app.exec();
}
