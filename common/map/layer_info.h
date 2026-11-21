#ifndef __LAYER_INFO_H__
#define __LAYER_INFO_H__

#include <vector>

#include "layer_type.h"
#include "tile_info.h"

struct LayerInfo {
    LayerType layer_type;
    std::vector<TileMapInfo> tiles;
};

#endif  // __LAYER_INFO_H__
