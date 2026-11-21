#ifndef __ZONE_STATE_H__
#define __ZONE_STATE_H__

#include <utility>
#include <vector>

#include "../../../map/tile_info.h"
#include "../game_operations.h"

namespace ServerOp {
struct ZoneStateDTO {
    std::vector<TileRuntimeInfo> tiles;
    explicit ZoneStateDTO(std::vector<TileRuntimeInfo>&& tiles): tiles(std::move(tiles)) {}
};
}  // namespace ServerOp

#endif  // __ZONE_STATE_H__
