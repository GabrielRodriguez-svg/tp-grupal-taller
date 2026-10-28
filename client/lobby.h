#ifndef CLIENT_LOBBY_H_
#define CLIENT_LOBBY_H_

#include <QObject>
#include <QString>
#include <memory>

#include "connect_task.h"
#include "connect_window.h"
#include "connection.h"
#include "main_menu_window.h"

class Lobby: public QObject {
    Q_OBJECT

private:
    std::unique_ptr<Connection> connection;
    ConnectWindow connect_window;
    std::unique_ptr<MainMenuWindow> main_menu;
    std::unique_ptr<ConnectTask> connect_task;

    void on_connect_finished();

private slots:
    void on_connect_requested(const QString& host, const QString& port);
    void on_new_game_requested();
    void on_load_game_requested();
    void on_join_game_requested();

public:
    Lobby();

    void start();

    ~Lobby() override;
};

#endif  // CLIENT_LOBBY_H
