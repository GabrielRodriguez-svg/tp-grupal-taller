#ifndef CLIENT_LOAD_GAME_WINDOW_H_
#define CLIENT_LOAD_GAME_WINDOW_H_

#include <cstdint>
#include <vector>

#include "game_info.h"
#include "lobby_window.h"

class ImageButton;
class QListWidget;

class LoadGameWindow: public LobbyWindow {
    Q_OBJECT

private:
    QListWidget* list;
    ImageButton* load_button;

signals:
    void load_requested(uint32_t game_id);

public:
    explicit LoadGameWindow(QWidget* parent = nullptr);

    void set_games(const std::vector<GameInfo>& games);
};

#endif  // CLIENT_LOAD_GAME_WINDOW_H_
