#ifndef __TILES_CHANGED_H__
#define __TILES_CHANGED_H__

#include <utility>
#include <vector>

#include "common/map/tile_info.h"

struct TilesChangedDTO {
    std::vector<TileRuntimeInfo> all_tiles_changed;

    explicit TilesChangedDTO(std::vector<TileRuntimeInfo>&& all_tiles_changed):
            all_tiles_changed(std::move(all_tiles_changed)) {}
};

#endif  // __TILES_CHANGED_H__
