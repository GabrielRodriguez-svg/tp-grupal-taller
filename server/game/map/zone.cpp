#include "zone.h"

Zone::Zone(const ZoneType type, std::map<SubzoneID, SubZone>&& subzones, const uint32_t width,
           const uint32_t height):
        type(type), dimensions(width, height), subzones(std::move(subzones)) {}

ZoneType Zone::get_type() const { return type; }

const Dimension& Zone::get_dimensions() const { return dimensions; }

const SubZone& Zone::get_subzone(const SubzoneID& subzone_id) const {
    return subzones.at(subzone_id);
}

const Tile& Zone::get_tile(const SubzoneID& id, const LayerType layer_type, const uint32_t x,
                           const uint32_t y) const {
    return subzones.at(id)
            .get_layer(layer_type)
            .get_tile(static_cast<size_t>(y) * dimensions.get_width() + x);
}


std::vector<LayerInfo> Zone::get_all_tiles() const { return get_all_tiles(0); }

std::vector<LayerInfo> Zone::get_all_tiles(const SubzoneID& subzone) const {
    return subzones.at(subzone).get_all_layers_with_tiles(dimensions.get_width(),
                                                          dimensions.get_height());
}


// const Layer& Zone::get_layer(const LayerType type) const { return manager.get_layer(type); }

// const Tile& Zone::get_tile(const LayerType layer_type, const uint32_t x, const uint32_t y) const
// {
//     if (x > dimensions.get_width() || y > dimensions.get_height()) {
//         throw std::runtime_error("Valores x/y no validos");
//     }
//     // const auto& layer = manager.get_layer(layer_type);
//     const auto idx = static_cast<size_t>(y) * dimensions.get_width() + x;
//     return ;
// }

// bool Zone::has_element(const TileType& tile_type) const {
//     for (const auto& [layer_type, layer]: manager.get_layers()) {
//         if (layer.has_tile(tile_type)) {
//             return true;
//         }
//     }
//     return false;
// }
