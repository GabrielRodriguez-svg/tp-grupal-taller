#include "subzone.h"

#include <algorithm>
#include <iterator>
#include <map>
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
                 std::map<TilePosition, TriggerTarget>&& triggers):
        id(id), layer_manager(std::move(layers)), triggers(std::move(triggers)) {}

const SubzoneID& SubZone::get_id() const { return id; }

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

    auto x_min_tile_pos = std::min(position.get_x() - 2, 0);
    auto x_max_tile_pos = std::min(position.get_x() + 2,
                                   static_cast<int>(width));  // para que no se pase de rango

    auto y_min_tile_pos = std::min(position.get_y() - 2, 0);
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
