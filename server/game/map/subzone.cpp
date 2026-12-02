#include "subzone.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

#include "common/loader/trigger_target.h"
#include "common/map/layer_info.h"
#include "common/map/layer_type.h"
#include "server/game/entity/position.h"
#include "server/game/map/layer.h"

#include "layer_manager.h"
#include "tile_position.h"

SubZone::SubZone(const SubzoneID& id, std::map<LayerType, Layer>&& layers,
                 std::map<TilePosition, TriggerTarget>&& triggers, uint32_t width, uint32_t height,
                 std::vector<uint8_t>&& collision,
                 std::vector<PrefabPlacement>&& prefab_placements):
        id(id),
        dimensions(width, height),
        layer_manager(std::move(layers)),
        collision(std::move(collision)),
        prefab_placements(std::move(prefab_placements)),
        triggers(std::move(triggers)) {
    const auto expected_size =
            static_cast<size_t>(dimensions.get_width()) * dimensions.get_height();
    if (!this->collision.empty() && this->collision.size() != expected_size) {
        throw std::invalid_argument("La matriz de collision no coincide con las dimensiones");
    }
}

const SubzoneID& SubZone::get_id() const { return id; }

const Dimension& SubZone::get_dimensions() const { return dimensions; }

bool SubZone::has_collision_matrix() const { return !collision.empty(); }

bool SubZone::is_collision_blocked(uint16_t x, uint16_t y) const {
    if (!has_collision_matrix()) {
        throw std::logic_error("La subzona no tiene una matriz de collision");
    }
    if (x >= dimensions.get_width() || y >= dimensions.get_height()) {
        throw std::out_of_range("Posicion fuera de rango en la matriz de collision");
    }
    return collision.at(static_cast<size_t>(y) * dimensions.get_width() + x) != 0;
}

const std::vector<PrefabPlacement>& SubZone::get_prefab_placements() const {
    return prefab_placements;
}

const Layer& SubZone::get_layer(const LayerType& type) const {
    return layer_manager.get_layer(type);
}

std::vector<LayerInfo> SubZone::get_all_layers_with_tiles() const {
    std::vector<LayerInfo> all_layers{};

    auto& layers = layer_manager.get_layers();

    std::transform(
            layers.begin(), layers.end(), std::back_inserter(all_layers), [](const auto& entry) {
                auto& layer = entry.second;
                return LayerInfo{.layer_type = layer.get_type(), .tiles = layer.get_all_tiles()};
            });

    return all_layers;
}

const TriggerTarget& SubZone::get_target(const TilePosition& position) const {
    return triggers.at(position);
}


bool SubZone::has_trigger(const TilePosition& position) const {
    return triggers.find(position) != triggers.end();
}
bool SubZone::is_near_to_trigger(const TilePosition& position, uint16_t width,
                                 uint16_t height) const {
    std::vector<TilePosition> near_positions{};

    auto x_min_tile_pos = std::max(position.get_x() - 2, 0);
    auto x_max_tile_pos = std::min(position.get_x() + 2,
                                   static_cast<int>(width));  // para que no se pase de rango

    auto y_min_tile_pos = std::max(position.get_y() - 2, 0);
    auto y_max_tile_pos = std::min(position.get_y() + 2, static_cast<int>(height));

    // posiciones candidatas
    for (auto y = y_min_tile_pos; y < y_max_tile_pos; y++) {
        for (auto x = x_min_tile_pos; x < x_max_tile_pos; x++) {
            auto pos = TilePosition(x, y);

            if (position != pos) {
                near_positions.push_back(pos);
            }
        }
    }

    return std::any_of(near_positions.begin(), near_positions.end(),
                       [this](const TilePosition& pos) {
                           if (has_trigger(pos)) {
                               return true;
                           }
                           return false;
                       });
}
