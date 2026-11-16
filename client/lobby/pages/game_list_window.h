#ifndef CLIENT_GAME_LIST_WINDOW_H_
#define CLIENT_GAME_LIST_WINDOW_H_

#include <QString>
#include <vector>

#include "lobby/pages/lobby_window.h"
#include "lobby/widgets/game_info.h"

class ImageButton;
class QLineEdit;
class QListWidget;

class GameListWindow: public LobbyWindow {
    Q_OBJECT

private:
    QListWidget* list;
    QLineEdit* code_input;
    ImageButton* join_button;
    ImageButton* refresh_button;

    void submit_code();

signals:
    void code_submitted(const QString& code);
    void refresh_requested();

public:
    explicit GameListWindow(QWidget* parent = nullptr);

    void set_games(const std::vector<GameInfo>& games);
    void set_busy(bool busy);
};

#endif  // CLIENT_GAME_LIST_WINDOW_H_
