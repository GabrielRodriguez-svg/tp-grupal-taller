#ifndef __SUBZONE_H__
#define __SUBZONE_H__

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "../../../common/loader/trigger_target.h"
#include "../../../common/map/layer_info.h"
#include "../../../common/map/layer_type.h"
#include "../../../common/map/tile_info.h"

#include "layer.h"
#include "layer_manager.h"
#include "tile_position.h"

using SubzoneID = uint8_t;

class SubZone {
private:
    SubzoneID id;
    LayerManager layer_manager;
    std::map<TilePosition, TriggerTarget> triggers;

public:
    SubZone(const SubzoneID& id, std::map<LayerType, Layer>&& layers,
            std::map<TilePosition, TriggerTarget>&& triggers);

    const SubzoneID& get_id() const;

    const Layer& get_layer(const LayerType& type) const;

    // retorna toda la información de cada layer con todos sus respectivos tiles de la subzona
    std::vector<LayerInfo> get_all_layers_with_tiles() const;

    const TriggerTarget& get_target(const TilePosition& position) const;

    bool has_trigger(const TilePosition& position) const;

    // retorna un booleano si la posición está cerca de 2 tiles de un trigger
    bool is_near_to_trigger(const TilePosition& position, uint16_t width, uint16_t height) const;
};

#endif  // __SUBZONE_H__
