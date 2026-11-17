#include "subzone.h"

#include <algorithm>
#include <cstdint>
#include <iterator>

#include "layer_manager.h"

SubZone::SubZone(const SubzoneID& id, std::map<LayerType, Layer>&& layers,
                 std::map<Position, TriggerTarget>&& triggers):
        id(id), layer_manager(std::move(layers)), triggers(std::move(triggers)) {}

const SubzoneID& SubZone::get_id() const { return id; }

const Layer& SubZone::get_layer(const LayerType& type) const {
    return layer_manager.get_layer(type);
}

std::vector<LayerInfo> SubZone::get_all_layers_with_tiles(uint16_t width, uint16_t height) const {
    std::vector<LayerInfo> all_layers{};

    for (const auto& layer: layer_manager.get_layers()) {

        std::transform(all_layers.begin(), all_layers.end(), std::back_inserter(all_layers),
                       [&layer, &width, &height]() {
                           return LayerInfo{.layer_type = layer.first,
                                            .tiles = layer.second.get_all_tiles(width, height)};
                       });
    }

    return all_layers;
}


const TriggerTarget& SubZone::get_target(const Position& position) const {
    return triggers.at(position);
}
