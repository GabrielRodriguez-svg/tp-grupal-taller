#ifndef CLIENT_CONNECT_WINDOW_H_
#define CLIENT_CONNECT_WINDOW_H_

#include <QString>

#include "lobby/pages/lobby_window.h"

class ImageButton;
class QLineEdit;

class ConnectWindow: public LobbyWindow {
    Q_OBJECT

private:
    QLineEdit* host_input;
    QLineEdit* port_input;
    ImageButton* connect_button;

signals:
    void connect_requested(const QString& host, const QString& port);

public:
    explicit ConnectWindow(QWidget* parent = nullptr);

    void set_busy(bool busy);
};

#endif  // CLIENT_CONNECT_WINDOW_H_
