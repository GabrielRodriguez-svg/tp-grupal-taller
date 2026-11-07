#ifndef CLIENT_LOBBY_H_
#define CLIENT_LOBBY_H_

#include <QObject>
#include <QString>
#include <cstdint>
#include <memory>

#include "connect_task.h"
#include "connection.h"
#include "lobby_frame.h"

class ConnectWindow;
class JoinGameWindow;
class MainMenuWindow;
class GameListWindow;

class Lobby: public QObject {
    Q_OBJECT

private:
    std::unique_ptr<Connection> connection;
    LobbyFrame frame;
    ConnectWindow* connect_page;
    MainMenuWindow* main_menu;
    GameListWindow* game_list_page;
    std::unique_ptr<ConnectTask> connect_task;

    void on_connect_finished();

private slots:
    void on_connect_requested(const QString& host, const QString& port);
    void on_new_game_requested();
    void on_load_game_requested();
    void on_list_games_requested();
    void on_join_requested(uint32_t game_id, const QString& code);
    void on_back_to_menu_requested();

public:
    Lobby();
    ~Lobby() override;

    void start();
};

#endif  // CLIENT_LOBBY_H_
