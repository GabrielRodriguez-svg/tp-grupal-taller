#include "game/ore_cells.h"

#include "common/protocol/inventory/ore_type.h"

static constexpr int CELL_SIZE = 32;
static constexpr int ROW_COAL = 1;
static constexpr int ROW_LAPIS_LAZULI = 2;
static constexpr int ROW_SILVER = 0;
static constexpr int ROW_GOLD = 3;

SDL2pp::Rect OreCells::cell_in_row(int row) {
    return SDL2pp::Rect(0, row * CELL_SIZE, CELL_SIZE, CELL_SIZE);
}

std::optional<SDL2pp::Rect> OreCells::cell_of(uint8_t subtype) {
    switch (static_cast<OreType>(subtype)) {
        case OreType::COAL:
            return cell_in_row(ROW_COAL);
        case OreType::LAPIS_LAZULI:
            return cell_in_row(ROW_LAPIS_LAZULI);
        case OreType::SILVER:
            return cell_in_row(ROW_SILVER);
        case OreType::GOLD:
            return cell_in_row(ROW_GOLD);
    }
    return std::nullopt;
}
