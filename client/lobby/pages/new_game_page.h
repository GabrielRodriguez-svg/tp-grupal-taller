#ifndef CLIENT_NEW_GAME_PAGE_H_
#define CLIENT_NEW_GAME_PAGE_H_

#include <QString>
#include <vector>

#include "common/map/map_info.h"
#include "lobby/pages/lobby_page.h"

class ImageButton;
class QLineEdit;
class QListWidget;

class NewGamePage: public LobbyPage {
    Q_OBJECT

private:
    QLineEdit* name_input;
    QListWidget* map_list;
    ImageButton* continue_button;

    void update_continue_enabled();
    void submit();

public:
    explicit NewGamePage(QWidget* parent = nullptr);

    void set_maps(const std::vector<MapInfo>& maps);
    void reset();

signals:
    void new_game_confirmed(const QString& game_name, MapID map_id);
};

#endif  // CLIENT_NEW_GAME_PAGE_H_
