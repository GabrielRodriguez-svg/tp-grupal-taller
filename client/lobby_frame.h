#ifndef CLIENT_LOBBY_FRAME_H_
#define CLIENT_LOBBY_FRAME_H_

#include <QPixmap>
#include <QWidget>

class QStackedWidget;

class LobbyFrame: public QWidget {
    Q_OBJECT

private:
    QPixmap original_background;
    QPixmap background;
    QStackedWidget* stack;
    QWidget* toolbar;

    void place_toolbar();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

public:
    explicit LobbyFrame(QWidget* parent = nullptr);

    void add_page(QWidget* page);
    void show_page(QWidget* page);
};

#endif  // CLIENT_LOBBY_FRAME_H_
