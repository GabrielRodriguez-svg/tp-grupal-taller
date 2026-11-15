#ifndef __SUBZONE_H__
#define __SUBZONE_H__

#include <map>
#include <utility>

#include "../../../common/loader/trigger_target.h"
#include "../../../common/map/layer_type.h"

#include "layer.h"
#include "layer_manager.h"

using SubzoneID = uint8_t;

class SubZone {
private:
    SubzoneID id;
    LayerManager layer_manager;
    std::map<Position, TriggerTarget> triggers;

public:
    SubZone(const SubzoneID& id, std::map<LayerType, Layer>&& layers,
            std::map<Position, TriggerTarget>&& triggers);

    const SubzoneID& get_id() const;

    const Layer& get_layer(const LayerType& type) const;

    const TriggerTarget& get_target(const Position& position) const;
};

#endif  // __SUBZONE_H__
