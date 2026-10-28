#include "client.h"

#include <QApplication>

#include "connect_window.h"

int Client::run(int& argc, char* argv[]) {
    QApplication qt_app(argc, argv);

    ConnectWindow window;
    window.show();

    return qt_app.exec();
}
