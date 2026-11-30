#include "layer_manager.h"

#include <map>
#include <utility>

#include "common/map/layer_type.h"
#include "server/game/map/layer.h"

LayerManager::LayerManager(std::map<LayerType, Layer>&& layers): layers(std::move(layers)) {}


const Layer& LayerManager::get_layer(const LayerType type) const { return layers.at(type); }

const std::map<LayerType, Layer>& LayerManager::get_layers() const { return layers; }
