#ifndef CLIENT_OPTION_SELECTOR_H_
#define CLIENT_OPTION_SELECTOR_H_

#include <QString>
#include <QWidget>

class ImageButton;
class QLabel;

class OptionSelector: public QWidget {
    Q_OBJECT

private:
    QLabel* value_label;
    ImageButton* prev_button;
    ImageButton* next_button;
    int min_option;
    int max_option;
    int current;

    void step(int delta);
    void refresh();

signals:
    void value_changed(int value);

public:
    OptionSelector(const QString& title, int options_count, bool optional,
                   QWidget* parent = nullptr);

    int value() const;
};

#endif  // CLIENT_OPTION_SELECTOR_H_
