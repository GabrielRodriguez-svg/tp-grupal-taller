#include "lobby/widgets/character_renderer.h"

#include <QDebug>
#include <QImage>
#include <QPainter>
#include <array>

namespace {
constexpr int BODY_X = 8;
constexpr int BODY_Y = 12;
constexpr int BODY_W = 16;
constexpr int BODY_H = 32;

constexpr int ARMS_X = 6 * BODY_W;

constexpr int HAIR_W = 16, HAIR_H = 32, HAIR_COLUMNS = 16, HAIR_GROUP_H = 96;
constexpr int HAT_SIZE = 20, HAT_COLUMNS = 12;
constexpr int HAT_DX = -2, HAT_DY = -4;
constexpr int ACC_SIZE = 16, ACC_COLUMNS = 8;
constexpr int SHIRT_W = 8, SHIRT_H = 8, SHIRT_CELL_H = 32, SHIRT_COLUMNS = 16;
constexpr int SHIRT_DX = 4, SHIRT_DY = 14;
constexpr int PANTS_BLOCK_W = 96;

using Table = std::array<int, CharacterRenderer::OPTIONS_COUNT>;
constexpr Table HAIR_STYLES = {1, 2, 3, 9, 10, 12, 16, 22, 35, 37};
constexpr Table HAT_STYLES = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
constexpr Table ACCESSORY_STYLES = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
constexpr Table PANTS_STYLES = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
constexpr Table SHIRT_STYLES = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
}  // namespace

QPixmap CharacterRenderer::tinted(const QPixmap& cell, const QColor& tint) {
    QImage image = cell.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QRgb p = image.pixel(x, y);
            image.setPixel(x, y,
                           qRgba(qRed(p) * tint.red() / 255, qGreen(p) * tint.green() / 255,
                                 qBlue(p) * tint.blue() / 255, qAlpha(p)));
        }
    }
    return QPixmap::fromImage(image);
}

CharacterRenderer::CharacterRenderer():
        bodies(":/bodies.png"),
        hair(":/hairstyles.png"),
        hats(":/hats.png"),
        pants(":/pants.png"),
        shirts(":/shirts.png"),
        accessories(":/accessories.png") {
    if (bodies.isNull() || hair.isNull() || hats.isNull() || pants.isNull() || shirts.isNull() ||
        accessories.isNull()) {
        qWarning() << "No se pudo cargar alguna hoja de sprites del personaje";
    }
}

QPixmap CharacterRenderer::render(const Appearance& appearance) const {
    QPixmap canvas(WIDTH, HEIGHT);
    canvas.fill(Qt::transparent);
    QPainter painter(&canvas);

    painter.drawPixmap(BODY_X, BODY_Y, bodies.copy(0, 0, BODY_W, BODY_H));

    const int pants_index = PANTS_STYLES.at(appearance.pants - 1);
    painter.drawPixmap(BODY_X, BODY_Y,
                       tinted(pants.copy(pants_index * PANTS_BLOCK_W, 0, BODY_W, BODY_H),
                              appearance.pants_color));

    const int shirt_index = SHIRT_STYLES.at(appearance.shirt - 1);
    painter.drawPixmap(BODY_X + SHIRT_DX, BODY_Y + SHIRT_DY,
                       shirts.copy((shirt_index % SHIRT_COLUMNS) * SHIRT_W,
                                   (shirt_index / SHIRT_COLUMNS) * SHIRT_CELL_H, SHIRT_W, SHIRT_H));

    painter.drawPixmap(BODY_X, BODY_Y, bodies.copy(ARMS_X, 0, BODY_W, BODY_H));

    if (appearance.hair != 0) {
        const int index = HAIR_STYLES.at(appearance.hair - 1);
        painter.drawPixmap(BODY_X, BODY_Y,
                           tinted(hair.copy((index % HAIR_COLUMNS) * HAIR_W,
                                            (index / HAIR_COLUMNS) * HAIR_GROUP_H, HAIR_W, HAIR_H),
                                  appearance.hair_color));
    }

    if (appearance.accessory != 0) {
        const int index = ACCESSORY_STYLES.at(appearance.accessory - 1);
        painter.drawPixmap(BODY_X, BODY_Y,
                           accessories.copy((index % ACC_COLUMNS) * ACC_SIZE,
                                            (index / ACC_COLUMNS) * ACC_SIZE, ACC_SIZE, ACC_SIZE));
    }

    if (appearance.hat != 0) {
        const int index = HAT_STYLES.at(appearance.hat - 1);
        painter.drawPixmap(BODY_X + HAT_DX, BODY_Y + HAT_DY,
                           hats.copy((index % HAT_COLUMNS) * HAT_SIZE,
                                     (index / HAT_COLUMNS) * HAT_SIZE, HAT_SIZE, HAT_SIZE));
    }

    return canvas;
}
