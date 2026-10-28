#ifndef CLIENT_LOBBY_WINDOW_H_
#define CLIENT_LOBBY_WINDOW_H_

#include <QPixmap>
#include <QWidget>

class QVBoxLayout;

class LobbyWindow: public QWidget {
    Q_OBJECT

private:
    QPixmap background;
    QVBoxLayout* content;

protected:
    QVBoxLayout* build_panel(int width, int height);

    void paintEvent(QPaintEvent* event) override;

public:
    explicit LobbyWindow(QWidget* parent = nullptr);
};

#endif  // CLIENT_LOBBY_WINDOW_H_
