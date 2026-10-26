#include "layer_manager.h"

#include "layer.h"
#include "layer_type.h"

LayerManager::LayerManager(std::map<LayerType, Layer>&& layers): layers(std::move(layers)) {}


const Layer& LayerManager::get_layer(const LayerType type) const { return layers.at(type); }

const std::map<LayerType, Layer>& LayerManager::get_layers() const { return layers; }
