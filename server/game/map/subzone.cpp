#include "subzone.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <utility>
#include <vector>

#include "common/loader/trigger_target.h"
#include "common/map/layer_info.h"
#include "common/map/layer_type.h"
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
