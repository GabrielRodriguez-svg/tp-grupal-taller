#ifndef CLIENT_MAIN_MENU_WINDOW_H_
#define CLIENT_MAIN_MENU_WINDOW_H_

#include "lobby/pages/lobby_window.h"

class MainMenuWindow: public LobbyWindow {
    Q_OBJECT

signals:
    void new_game_requested();
    void load_game_requested();
    void list_games_requested();
    void join_with_code_requested();

public:
    explicit MainMenuWindow(QWidget* parent = nullptr);
};

#endif  // CLIENT_MAIN_MENU_WINDOW_H_
