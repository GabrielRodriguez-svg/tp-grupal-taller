#include "subzone.h"

#include <algorithm>
#include <cstdint>
#include <iterator>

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

    for (const auto& layer: layer_manager.get_layers()) {

        std::transform(all_layers.begin(), all_layers.end(), std::back_inserter(all_layers),
                       [&layer]() {
                           return LayerInfo{.layer_type = layer.first,
                                            .tiles = layer.second.get_all_tiles()};
                       });
    }

    return all_layers;
}


const TriggerTarget& SubZone::get_target(const TilePosition& position) const {
    return triggers.at(position);
}
