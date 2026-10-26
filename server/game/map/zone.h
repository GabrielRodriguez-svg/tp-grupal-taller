#ifndef __ZONE_H__
#define __ZONE_H__

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "./tile.h"

#include "dimension.h"
#include "layer.h"
#include "layer_manager.h"
#include "layer_type.h"
#include "tile_type.h"
#include "zone_type.h"


class Zone {
private:
    ZoneType type;
    Dimension dimensions;
    LayerManager manager;

public:
    Zone(const ZoneType type, std::map<LayerType, Layer>&& layers, const uint32_t width,
         const uint32_t height);


    ZoneType get_type() const;

    const Dimension& get_dimensions() const;

    const Layer& get_layer(const LayerType type) const;

    const Tile& get_tile(const LayerType type, const uint32_t x, const uint32_t y) const;

    bool has_element(const TileType& tile_type) const;
};

#endif  // __ZONE_H__
