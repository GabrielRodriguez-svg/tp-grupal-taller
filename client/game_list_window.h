#ifndef CLIENT_GAME_LIST_WINDOW_H_
#define CLIENT_GAME_LIST_WINDOW_H_

#include <QString>
#include <cstdint>
#include <vector>

#include "game_info.h"
#include "lobby_window.h"

class ImageButton;
class QLineEdit;
class QListWidget;

class GameListWindow: public LobbyWindow {
    Q_OBJECT

private:
    QListWidget* list;
    QWidget* join_row;
    QLineEdit* code_input;
    ImageButton* join_button;
    ImageButton* refresh_button;

    void submit_code();
    void update_join_row();

signals:
    void join_requested(uint32_t game_id, const QString& code);
    void refresh_requested();

public:
    explicit GameListWindow(QWidget* parent = nullptr);

    void set_games(const std::vector<GameInfo>& games);
    void set_busy(bool busy);
};

#endif  // CLIENT_GAME_LIST_WINDOW_H_
