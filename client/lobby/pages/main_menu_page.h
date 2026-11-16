#ifndef CLIENT_MAIN_MENU_PAGE_H_
#define CLIENT_MAIN_MENU_PAGE_H_

#include "lobby/pages/lobby_page.h"

class MainMenuPage: public LobbyPage {
    Q_OBJECT

signals:
    void new_game_requested();
    void load_game_requested();
    void list_games_requested();
    void join_with_code_requested();

public:
    explicit MainMenuPage(QWidget* parent = nullptr);
};

#endif  // CLIENT_MAIN_MENU_PAGE_H_
