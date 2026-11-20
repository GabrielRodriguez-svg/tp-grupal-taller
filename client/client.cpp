#include "client.h"

#include <QApplication>
#include <QCoreApplication>

#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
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

    SDL2pp::SDL sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    SDL2pp::SDLTTF ttf;
    AudioPlayer audio;

    Lobby lobby(audio);
    lobby.start();

    return qt_app.exec();
}
