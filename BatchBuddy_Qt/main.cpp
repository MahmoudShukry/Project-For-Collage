#include "MainWindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Batch Buddy");
    QApplication::setOrganizationName("BatchBuddy");

    MainWindow window;
    window.show();

    return app.exec();
}
