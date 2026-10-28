#ifndef CLIENT_JOIN_GAME_WINDOW_H
#define CLIENT_JOIN_GAME_WINDOW_H

#include <QString>

#include "lobby_window.h"

class ImageButton;
class QLineEdit;
class QKeyEvent;

class JoinGameWindow: public LobbyWindow {
    Q_OBJECT

private:
    QLineEdit* code_input;
    ImageButton* join_button;

signals:
    void code_submitted(const QString& code);

public:
    explicit JoinGameWindow(QWidget* parent = nullptr);

    void clear();
};

#endif  // CLIENT_JOIN_GAME_WINDOW_H
