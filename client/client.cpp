#include "client.h"

#include <QApplication>
#include <QCoreApplication>

#include "lobby/lobby.h"
#include "lobby/theme.h"

namespace {
constexpr const char* APP_NAME = "stardew-valley";
}  // namespace

int Client::run(int& argc, char* argv[]) {
    QApplication qt_app(argc, argv);
    QCoreApplication::setApplicationName(APP_NAME);

    Theme theme;
    theme.apply(qt_app);

    Lobby lobby;
    lobby.start();

    return qt_app.exec();
}
