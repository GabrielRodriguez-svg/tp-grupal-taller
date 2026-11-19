#ifndef CLIENT_CHARACTER_RENDERER_H_
#define CLIENT_CHARACTER_RENDERER_H_

#include <QPixmap>

#include "lobby/model/appearance.h"

class QPainter;

class CharacterRenderer {
private:
    QPixmap bodies;
    QPixmap hair;
    QPixmap hats;
    QPixmap pants;
    QPixmap shirts;
    QPixmap accessories;

    static QPixmap tinted(const QPixmap& cell, const QColor& tint);

    void draw_frame(QPainter& painter, const Appearance& appearance, int row, int step, int x,
                    int y) const;

public:
    static constexpr int OPTIONS_COUNT = 10;
    static constexpr int WIDTH = 32;
    static constexpr int HEIGHT = 40;
    static constexpr int ROW_FRONT = 0;
    static constexpr int ROW_SIDE = 1;
    static constexpr int ROW_BACK = 2;
    static constexpr int ROWS = 3;
    static constexpr int STEPS = 3;

    CharacterRenderer();

    QPixmap render(const Appearance& appearance) const;

    QPixmap render_sheet(const Appearance& appearance) const;
};

#endif  // CLIENT_CHARACTER_RENDERER_H_
