#ifndef CLIENT_LOAD_GAME_PAGE_H_
#define CLIENT_LOAD_GAME_PAGE_H_

#include <vector>

#include "lobby/model/game_info.h"
#include "lobby/model/saved_games.h"
#include "lobby/pages/lobby_page.h"

class CharacterRenderer;
class ImageButton;
class QListWidget;

class LoadGamePage: public LobbyPage {
    Q_OBJECT

private:
    const CharacterRenderer& renderer;
    QListWidget* list;
    ImageButton* load_button;

signals:
    void load_requested(GameID game_id);

public:
    explicit LoadGamePage(const CharacterRenderer& renderer, QWidget* parent = nullptr);

    void set_games(const std::vector<SavedGame>& saved, const std::vector<GameEntry>& infos);
};

#endif  // CLIENT_LOAD_GAME_PAGE_H_
