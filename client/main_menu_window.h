#ifndef CLIENT_MAIN_MENU_WINDOW_H_
#define CLIENT_MAIN_MENU_WINDOW_H_

#include <QWidget>

class MainMenuWindow: public QWidget {
    Q_OBJECT

signals:
    void new_game_requested();
    void load_game_requested();
    void join_game_requested();

public:
    explicit MainMenuWindow(QWidget* parent = nullptr);
};

#endif  // CLIENT_MAIN_MENU_WINDOW_H_
