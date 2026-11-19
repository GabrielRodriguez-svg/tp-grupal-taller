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

signals:
    void mute_toggled(bool muted);
    void settings_requested();

public:
    explicit LobbyFrame(QWidget* parent = nullptr);

    void add_page(QWidget* page);
    void show_page(QWidget* page);

    QWidget* current_page() const;
};

#endif  // CLIENT_LOBBY_FRAME_H_
