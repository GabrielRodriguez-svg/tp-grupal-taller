#ifndef CLIENT_CHARACTER_PREVIEW_H_
#define CLIENT_CHARACTER_PREVIEW_H_

#include <QColor>
#include <QFrame>
#include <QPixmap>

#include "lobby/model/appearance.h"

class CharacterPreview: public QFrame {
    Q_OBJECT

private:
    QPixmap bodies;
    QPixmap hair;
    QPixmap hats;
    QPixmap pants;
    QPixmap shirts;
    QPixmap accessories;
    QPixmap background;
    QPixmap backdrop;
    QPixmap character;

    QRect inner_rect() const;
    void rebuild_backdrop();

public:
    static constexpr int OPTIONS_COUNT = 10;

    explicit CharacterPreview(QWidget* parent = nullptr);

    void set_appearance(const Appearance& appearance, const QColor& hair_color,
                        const QColor& pants_color);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
};

#endif  // CLIENT_CHARACTER_PREVIEW_H_
