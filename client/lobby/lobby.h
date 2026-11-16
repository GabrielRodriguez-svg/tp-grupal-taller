#ifndef CLIENT_LOBBY_H_
#define CLIENT_LOBBY_H_

#include <QObject>
#include <QString>
#include <cstdint>
#include <memory>

#include "common/constants.h"
#include "lobby/lobby_frame.h"
#include "lobby/model/saved_games.h"
#include "lobby/pages/character_window.h"
#include "lobby/pages/new_game_window.h"
#include "lobby/widgets/code_overlay.h"
#include "net/connect_task.h"
#include "net/connection.h"

class ConnectWindow;
class JoinGameWindow;
class MainMenuWindow;
class GameListWindow;
class LoadGameWindow;

class Lobby: public QObject {
    Q_OBJECT

private:
    std::unique_ptr<Connection> connection;
    LobbyFrame frame;
    CodeOverlay* code_overlay;
    ConnectWindow* connect_page;
    MainMenuWindow* main_menu;
    NewGameWindow* new_game_page;
    GameListWindow* game_list_page;
    LoadGameWindow* load_game_page;
    CharacterWindow* character_page;
    CharacterWindow::Mode character_mode;
    QString pending_code;
    QString pending_game_name;
    MapID pending_map_id = 0;
    QWidget* character_return_page = nullptr;
    SavedGames saved_games;
    std::unique_ptr<ConnectTask> connect_task;

    void on_connect_finished();

private slots:
    void on_connect_requested(const QString& host, const QString& port);

    void on_new_game_requested();
    void on_load_game_requested();
    void on_list_games_requested();

    void on_new_game_confirmed(const QString& game_name, MapID map_id);

    void on_code_submitted(const QString& code);
    void on_load_game_selected(GameID game_id);

    void on_character_confirmed(const QString& name, const Appearance& appearance);
    void on_character_back_requested();

    void on_back_to_menu_requested();

public:
    Lobby();
    ~Lobby() override;

    void start();
};

#endif  // CLIENT_LOBBY_H_
