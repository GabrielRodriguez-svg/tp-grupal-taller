#ifndef CLIENT_LOBBY_WINDOW_H_
#define CLIENT_LOBBY_WINDOW_H_

#include <QWidget>

class QLineEdit;
class QString;
class QVBoxLayout;
class QLabel;

class LobbyWindow: public QWidget {
    Q_OBJECT

signals:
    void back_requested();

protected:
    QVBoxLayout* build_panel(bool with_logo = true);
    void add_field(QVBoxLayout* inner, const QString& text, QLineEdit* input, bool framed = false);
    QLabel* create_title(const QString& text);

public:
    explicit LobbyWindow(QWidget* parent = nullptr);
};

#endif  // CLIENT_LOBBY_WINDOW_H_
