#ifndef CLIENT_COLOR_SELECTOR_H_
#define CLIENT_COLOR_SELECTOR_H_

#include <QColor>
#include <QString>
#include <QWidget>

class QLabel;
class QSlider;

class ColorSelector: public QWidget {
    Q_OBJECT

private:
    QSlider* hue;
    QSlider* saturation;
    QSlider* brightness;

    void refresh_grooves();

public:
    ColorSelector(const QString& title, const QColor& initial, QWidget* parent = nullptr);

    QColor color() const;

signals:
    void color_changed(const QColor& color);
};

#endif  // CLIENT_COLOR_SELECTOR_H_
