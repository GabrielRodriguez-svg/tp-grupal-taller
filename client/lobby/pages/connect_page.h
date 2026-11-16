#ifndef CLIENT_CONNECT_PAGE_H_
#define CLIENT_CONNECT_PAGE_H_

#include <QString>

#include "lobby/pages/lobby_page.h"

class ImageButton;
class QLineEdit;

class ConnectPage: public LobbyPage {
    Q_OBJECT

private:
    QLineEdit* host_input;
    QLineEdit* port_input;
    ImageButton* connect_button;

    void submit();

signals:
    void connect_requested(const QString& host, const QString& port);

public:
    explicit ConnectPage(QWidget* parent = nullptr);

    void set_busy(bool busy);
};

#endif  // CLIENT_CONNECT_PAGE_H_
