#ifndef CLIENT_GAME_LIST_PAGE_H_
#define CLIENT_GAME_LIST_PAGE_H_

#include <QString>
#include <vector>

#include "lobby/model/game_info.h"
#include "lobby/pages/lobby_page.h"

class ImageButton;
class QLineEdit;
class QListWidget;

class GameListPage: public LobbyPage {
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
    explicit GameListPage(QWidget* parent = nullptr);

    void set_games(const std::vector<GameEntry>& games);
    void set_busy(bool busy);
};

#endif  // CLIENT_GAME_LIST_PAGE_H_
