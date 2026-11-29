#include "game/tile_status.h"

TileStatus::TileStatus(uint8_t value): value(value) {}

bool TileStatus::has(TileFlags flag) const { return (value & static_cast<uint8_t>(flag)) != 0; }

bool TileStatus::any() const { return value != 0; }

bool TileStatus::tilled() const { return has(TileFlags::TILE_FLAG_TILLED); }

bool TileStatus::watered() const { return has(TileFlags::TILE_FLAG_WATERED); }

bool TileStatus::needs_water() const { return has(TileFlags::TILE_FLAG_NEEDS_WATER); }

bool TileStatus::ready_to_harvest() const { return has(TileFlags::TILE_FLAG_READY_TO_HARVEST); }
