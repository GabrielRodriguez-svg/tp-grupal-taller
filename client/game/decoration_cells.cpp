#include "game/decoration_cells.h"

#include <array>
#include <cstddef>

#include "common/protocol/inventory/decoration_type.h"

struct Area {
    int x;
    int y;
    int w;
    int h;
};

static constexpr std::array<Area, 14> AREAS = {{
        {48, 0, 16, 32},      // CHAIR
        {0, 569, 32, 23},     // SMALL_TABLE
        {112, 405, 80, 43},   // TABLE
        {0, 144, 31, 32},     // ARMCHAIR
        {80, 640, 32, 48},    // LIBRARY
        {0, 356, 32, 28},     // DRESSER
        {0, 688, 15, 32},     // POT
        {50, 736, 13, 31},    // LAMP
        {176, 720, 48, 32},   // SMALL_RUG
        {354, 1362, 78, 62},  // LARGE_RUG
        {0, 896, 32, 80},     // FIRE_PLACE
        {550, 414, 56, 38},   // PIANO
        {530, 5, 32, 35},     // TV
        {564, 145, 27, 41},   // PICTURE_LEDGE
}};

static constexpr int FIRST_DECORATION = 1;

static_assert(AREAS.size() ==
                      static_cast<std::size_t>(ItemDecorationType::COUNT) - FIRST_DECORATION,
              "Falta o sobra un rectángulo para algún tipo de decoración");

std::optional<SDL2pp::Rect> DecorationCells::cell_of(uint8_t subtype) {
    if (subtype < FIRST_DECORATION ||
        subtype - FIRST_DECORATION >= static_cast<int>(AREAS.size())) {
        return std::nullopt;
    }
    const Area& area = AREAS[subtype - FIRST_DECORATION];
    return SDL2pp::Rect(area.x, area.y, area.w, area.h);
}
