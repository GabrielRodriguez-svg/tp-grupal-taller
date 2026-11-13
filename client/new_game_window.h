#ifndef CLIENT_NEW_GAME_WINDOW_H_
#define CLIENT_NEW_GAME_WINDOW_H_

#include <QString>
#include <cstdint>
#include <vector>

#include "lobby_window.h"
#include "map_info.h"

class ImageButton;
class QLineEdit;
class QListWidget;

class NewGameWindow: public LobbyWindow {
    Q_OBJECT

private:
    QLineEdit* name_input;
    QListWidget* map_list;
    ImageButton* continue_button;

    void update_continue_enabled();
    void submit();

public:
    explicit NewGameWindow(QWidget* parent = nullptr);

    void set_maps(const std::vector<MapInfo>& maps);
    void reset();

signals:
    void new_game_confirmed(const QString& game_name, uint16_t map_id);
};

#endif  // CLIENT_NEW_GAME_WINDOW_H_
