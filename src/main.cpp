#include <QApplication>
#include "MainWindow.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("WingClient");
    app.setOrganizationName("WingClient");
    MainWindow w;
    w.show();
    return app.exec();
}
