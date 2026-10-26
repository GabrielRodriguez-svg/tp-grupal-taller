#include "zone.h"

#include <stdexcept>

#include "error/layer_error.h"

#include "layer_type.h"
#include "tile_type.h"

Zone::Zone(const ZoneType type, std::map<LayerType, Layer>&& layers, const uint32_t width,
           const uint32_t height):
        type(type), dimensions(width, height), manager(std::move(layers)) {

    auto size_required = dimensions.get_height() * dimensions.get_width();
    for (const auto& [layer_type, layer]: manager.get_layers()) {
        if (layer.get_size() != size_required) {
            throw LayerError(layer_type);
        }
    }
}

ZoneType Zone::get_type() const { return type; }

const Dimension& Zone::get_dimensions() const { return dimensions; }

const Layer& Zone::get_layer(const LayerType type) const { return manager.get_layer(type); }

const Tile& Zone::get_tile(const LayerType layer_type, const uint32_t x, const uint32_t y) const {
    if (x > dimensions.get_width() || y > dimensions.get_height()) {
        throw std::runtime_error("Valores x/y no validos");
    }
    const auto& layer = manager.get_layer(layer_type);
    const auto idx = static_cast<size_t>(y) * dimensions.get_width() + x;
    return layer.get_tile(idx);
}

bool Zone::has_element(const TileType& tile_type) const {
    for (const auto& [layer_type, layer]: manager.get_layers()) {
        if (layer.has_tile(tile_type)) {
            return true;
        }
    }
    return false;
}
