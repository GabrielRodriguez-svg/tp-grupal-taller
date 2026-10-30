#ifndef __SUBZONE_H__
#define __SUBZONE_H__

#include <map>

#include "layer.h"
#include "layer_manager.h"
#include "layer_type.h"

using SubzoneID = uint8_t;

class SubZone {
private:
    LayerManager layer_manager;
    SubzoneID id;

public:
    SubZone(const SubzoneID& id, std::map<LayerType, Layer>&& layers);

    const SubzoneID& get_id();

    const Layer& get_layer(const LayerType& type);
};

#endif  // __SUBZONE_H__
