#include "game/slot_layout.h"

SlotLayout::SlotLayout(int x, int y, int columns, int count):
        x(x), y(y), columns(columns), count(count) {}

int SlotLayout::width_of(int columns) { return 2 * BORDER + columns * SLOT_SIZE; }

int SlotLayout::height_of(int columns, int count) {
    return 2 * BORDER + rows_of(columns, count) * SLOT_SIZE;
}

SDL2pp::Rect SlotLayout::frame() const {
    return SDL2pp::Rect(x, y, width_of(columns), height_of(columns, count));
}

SDL2pp::Rect SlotLayout::cell(int index) const {
    return SDL2pp::Rect(x + BORDER + (index % columns) * SLOT_SIZE,
                        y + BORDER + (index / columns) * SLOT_SIZE, SLOT_SIZE, SLOT_SIZE);
}

std::optional<int> SlotLayout::slot_at(int point_x, int point_y) const {
    const SDL_Point point = {point_x, point_y};
    for (int i = 0; i < count; ++i) {
        const SDL2pp::Rect area = cell(i);
        if (SDL_PointInRect(&point, &area)) {
            return i;
        }
    }
    return std::nullopt;
}

// private methods

int SlotLayout::rows_of(int columns, int count) { return (count + columns - 1) / columns; }
