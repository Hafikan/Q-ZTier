#include "mainwindow.h"

#include <QApplication>
#include <QFile>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Q-ZTier");
    app.setApplicationVersion("0.1");
    app.setOrganizationName("Q-ZTier");

    // Load dark theme
    QFile styleFile(":/darktheme.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
        styleFile.close();
    }

    MainWindow w;
    w.show();
    return app.exec();
}
