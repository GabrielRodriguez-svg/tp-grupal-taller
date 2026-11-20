#ifndef CLIENT_LOBBY_FRAME_H_
#define CLIENT_LOBBY_FRAME_H_

#include <QPixmap>
#include <QWidget>
#include <vector>

class QStackedWidget;

/*
    Ventana principal del lobby: dibuja el fondo y la barra de herramientas, aloja las pantallas y
   lleva el historial de navegación para poder volver a la anterior.
*/
class LobbyFrame: public QWidget {
    Q_OBJECT

private:
    QPixmap original_background;
    QPixmap background;
    QStackedWidget* stack;
    QWidget* toolbar;
    std::vector<QWidget*> history;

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
    void go_back();
    void reset_to(QWidget* page);
    QWidget* current_page() const;
};

#endif  // CLIENT_LOBBY_FRAME_H_
