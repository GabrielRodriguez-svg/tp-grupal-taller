#include "client.h"

#include <QApplication>

#include "lobby.h"

int Client::run(int& argc, char* argv[]) {
    QApplication qt_app(argc, argv);

    Lobby lobby;
    lobby.start();

    return qt_app.exec();
}
