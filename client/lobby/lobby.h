#ifndef CLIENT_LOBBY_H_
#define CLIENT_LOBBY_H_

#include <QObject>
#include <QString>
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "common/constants.h"
#include "common/map/map_info.h"
#include "common/protocol/lobby_protocol.h"
#include "lobby/async_runner.h"
#include "lobby/lobby_frame.h"
#include "lobby/model/entry_intent.h"
#include "lobby/model/saved_games.h"
#include "lobby/pages/character_page.h"
#include "lobby/widgets/character_renderer.h"
#include "net/server_link.h"

class ConnectPage;
class MainMenuPage;
class NewGamePage;
class LoadGamePage;
class GameListPage;
class SettingsPage;

/*
    Coordina el flujo del lobby: conecta las pantallas con las operaciones de red y lanza el juego
   una vez que el jugador entra a una partida.
*/
class Lobby: public QObject {
    Q_OBJECT

private:
    struct EnterResult {
        LobbyStatus status = LobbyStatus::SUCCESS;
        GameID game_id = 0;
    };

    AudioPlayer& audio;
    ServerLink server_link;
    AsyncRunner async_runner;
    CharacterRenderer character_renderer;
    LobbyFrame frame;
    QWidget* settings_return_page = nullptr;
    ConnectPage* connect_page;
    MainMenuPage* main_menu_page;
    NewGamePage* new_game_page;
    LoadGamePage* load_game_page;
    GameListPage* game_list_page;
    SettingsPage* settings_page;
    CharacterPage* character_page;
    std::optional<EntryIntent> entry_intent;
    QWidget* character_return_page = nullptr;
    SavedGames saved_games;

    void reconnect();
    void enter_game(LobbyStatus status, GameID game_id, const Appearance& appearance);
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
    void on_task_failed(const QString& message);

public:
    explicit Lobby(AudioPlayer& audio_player);

    void start();
};

#endif  // CLIENT_LOBBY_H_
