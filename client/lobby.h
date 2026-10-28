#ifndef CLIENT_LOBBY_H_
#define CLIENT_LOBBY_H_

#include <QObject>
#include <QString>
#include <memory>

#include "connect_window.h"
#include "connection.h"
#include "main_menu_window.h"

class Lobby: public QObject {
    Q_OBJECT

private:
    std::unique_ptr<Connection> connection;
    ConnectWindow connect_window;
    std::unique_ptr<MainMenuWindow> main_menu;

private slots:
    void on_connect_requested(const QString& host, const QString& port);

public:
    Lobby();

    void start();
};

#endif  // CLIENT_LOBBY_H
