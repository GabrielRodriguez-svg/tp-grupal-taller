#ifndef CLIENT_LOAD_GAME_PAGE_H_
#define CLIENT_LOAD_GAME_PAGE_H_

#include <cstdint>
#include <vector>

#include "lobby/model/game_info.h"
#include "lobby/pages/lobby_page.h"

class ImageButton;
class QListWidget;

class LoadGamePage: public LobbyPage {
    Q_OBJECT

private:
    QListWidget* list;
    ImageButton* load_button;

signals:
    void load_requested(GameID game_id);

public:
    explicit LoadGamePage(QWidget* parent = nullptr);

    void set_games(const std::vector<GameInfo>& games);
};

#endif  // CLIENT_LOAD_GAME_PAGE_H_
