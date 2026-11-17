#ifndef CLIENT_CHARACTER_RENDERER_H_
#define CLIENT_CHARACTER_RENDERER_H_

#include <QColor>
#include <QPixmap>

#include "lobby/model/appearance.h"

class CharacterRenderer {
private:
    QPixmap bodies;
    QPixmap hair;
    QPixmap hats;
    QPixmap pants;
    QPixmap shirts;
    QPixmap accessories;

    static QPixmap tinted(const QPixmap& cell, const QColor& tint);

public:
    static constexpr int OPTIONS_COUNT = 10;
    static constexpr int WIDTH = 32;
    static constexpr int HEIGHT = 48;

    CharacterRenderer();

    QPixmap render(const Appearance& appearance) const;
};

#endif  // CLIENT_CHARACTER_RENDERER_H_
