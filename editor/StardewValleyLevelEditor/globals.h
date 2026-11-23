#ifndef GLOBALS_H
#define GLOBALS_H

#include <QString>

namespace EditorConfig {
constexpr int TILE_SIZE = 16;
constexpr int MAP_WIDTH = 50;
constexpr int MAP_HEIGHT = 50;
constexpr int LAYER_COUNT = 3;
constexpr int TRIGGER_LAYER = LAYER_COUNT;
constexpr int MARGIN_SIZE = 10;

constexpr double UI_ZOOM = 3.0;

const QString DEFAULT_SPRITE_SHEET_PATH = ":/ground_01_16x16.png";
const QString DEFAULT_SPRITE_SHEET_NAME = "ground_01_16x16.png";


inline QString getTileLogicalId(const QString& spriteSheetName, int srcX, int srcY) {
    if (spriteSheetName == "ground_01_16x16.png") {
        if (srcX == 0 && srcY == 0)
            return "GRASS";
        if (srcX == 1 && srcY == 0)
            return "WATER";
        if (srcX == 2 && srcY == 0)
            return "SOIL";
        if (srcX == 0 && srcY == 1)
            return "VPATH";
    }

    return "UNKNOWN";
}

const QString LAYER_NAMES[3] = {"ground", "structures", "objects"};
}  // namespace EditorConfig

#endif  // GLOBALS_H
