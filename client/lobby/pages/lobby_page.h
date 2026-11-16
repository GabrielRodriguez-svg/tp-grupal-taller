#ifndef CLIENT_LOBBY_PAGE_H_
#define CLIENT_LOBBY_PAGE_H_

#include <QWidget>

class QString;
class QVBoxLayout;
class QLabel;

class LobbyPage: public QWidget {
    Q_OBJECT

signals:
    void back_requested();

protected:
    QVBoxLayout* build_panel(bool with_logo = true);
    void add_field(QVBoxLayout* inner, const QString& text, QWidget* input, bool framed = false);
    QLabel* create_title(const QString& text);
    QLabel* build_header(QVBoxLayout* inner, const QString& title_text,
                         QWidget* right_widget = nullptr);
    void add_footer_button(QVBoxLayout* inner, QWidget* button);

public:
    explicit LobbyPage(QWidget* parent = nullptr);
};

#endif  // CLIENT_LOBBY_PAGE_H_
