#ifndef CLIENT_LOBBY_H_
#define CLIENT_LOBBY_H_

#include <QObject>
#include <QString>
#include <functional>
#include <memory>
#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "common/constants.h"
#include "common/map/map_info.h"
#include "common/protocol/lobby_protocol.h"
#include "lobby/lobby_frame.h"
#include "lobby/model/saved_games.h"
#include "lobby/pages/character_page.h"
#include "lobby/widgets/character_renderer.h"
#include "net/async_task.h"
#include "net/connection.h"

class ConnectPage;
class MainMenuPage;
class NewGamePage;
class LoadGamePage;
class GameListPage;
class CodeOverlay;
class SettingsPage;

class Lobby: public QObject {
    Q_OBJECT

private:
    enum class CharacterMode { NEW_GAME, JOIN_GAME };

    struct EnterResult {
        LobbyStatus status = LobbyStatus::SUCCESS;
        GameID game_id = 0;
    };

    SDL2pp::SDL sdl{SDL_INIT_VIDEO | SDL_INIT_AUDIO};
    SDL2pp::SDLTTF ttf;
    AudioPlayer audio;
    std::unique_ptr<Connection> connection;
    CharacterRenderer character_renderer;
    Appearance player_appearance;
    LobbyFrame frame;
    CodeOverlay* code_overlay;
    SettingsPage* settings_page;
    QWidget* settings_return_page = nullptr;
    ConnectPage* connect_page;
    MainMenuPage* main_menu;
    NewGamePage* new_game_page;
    GameListPage* game_list_page;
    LoadGamePage* load_game_page;
    CharacterPage* character_page;
    CharacterMode character_mode;
    QString pending_code;
    QString pending_game_name;
    MapID pending_map_id = 0;
    QWidget* character_return_page = nullptr;
    SavedGames saved_games;
    std::unique_ptr<AsyncTask> task;
    std::function<void()> task_done;
    std::string host_name;
    std::string service;

    void run_async(std::function<void()> work, std::function<void()> on_success);
    void on_task_finished();
    void connect_to_server();
    void reconnect();
    void enter_game(LobbyStatus status, GameID game_id);
    static QString status_message(LobbyStatus status);

private slots:
    void on_connect_requested(const QString& host, const QString& port);
    void on_new_game_requested();
    void on_new_game_confirmed(const QString& game_name, MapID map_id);
    void on_load_game_requested();
    void on_load_game_selected(GameID game_id);
    void on_list_games_requested();
    void on_code_submitted(const QString& code);
    void on_character_confirmed(const QString& name, const Appearance& appearance);
    void on_character_back_requested();
    void on_back_to_menu_requested();
    void on_settings_requested();
    void on_settings_back_requested();

public:
    Lobby();
    ~Lobby() override;

    void start();
};

#endif  // CLIENT_LOBBY_H_
