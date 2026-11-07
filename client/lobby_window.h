#ifndef CLIENT_LOBBY_WINDOW_H_
#define CLIENT_LOBBY_WINDOW_H_

#include <QLineEdit>
#include <QPixmap>
#include <QWidget>

class QVBoxLayout;
class QKeyEvent;
class QResizeEvent;

class LobbyWindow: public QWidget {
    Q_OBJECT

signals:
    void back_requested();

protected:
    QVBoxLayout* build_panel(int width, int height, bool with_logo = true);

    void add_field(QVBoxLayout* inner, const QString& text, QLineEdit* input);

    void add_back_button();

public:
    explicit LobbyWindow(QWidget* parent = nullptr);
};

#endif  // CLIENT_LOBBY_WINDOW_H_
