#include "client.h"

#include <QApplication>

#include "lobby/lobby.h"
#include "lobby/theme.h"

int Client::run(int& argc, char* argv[]) {
    QApplication qt_app(argc, argv);

    Theme theme;
    theme.apply(qt_app);

    Lobby lobby;
    lobby.start();

    return qt_app.exec();
}
