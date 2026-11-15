#include "subzone.h"

#include "layer_manager.h"

SubZone::SubZone(const SubzoneID& id, std::map<LayerType, Layer>&& layers,
                 std::map<Position, TriggerTarget>&& triggers):
        id(id), layer_manager(std::move(layers)), triggers(std::move(triggers)) {}

const SubzoneID& SubZone::get_id() const { return id; }

const Layer& SubZone::get_layer(const LayerType& type) const {
    return layer_manager.get_layer(type);
}

const TriggerTarget& SubZone::get_target(const Position& position) const {
    return triggers.at(position);
}
