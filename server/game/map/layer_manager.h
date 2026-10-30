#ifndef __LAYER_MANAGER_H__
#define __LAYER_MANAGER_H__

#include <map>
#include <utility>
#include <vector>

#include "../../../common/map/layer_type.h"

#include "layer.h"

class LayerManager {
private:
    std::map<LayerType, Layer> layers;

public:
    explicit LayerManager(std::map<LayerType, Layer>&& layers);

    const Layer& get_layer(const LayerType type) const;

    const std::map<LayerType, Layer>& get_layers() const;
};

#endif  // __LAYER_MANAGER_H__
