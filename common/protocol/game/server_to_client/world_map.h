#ifndef __WORLD_MAP_SERVER_H__
#define __WORLD_MAP_SERVER_H__

#include <cstdint>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/map/layer_info.h"
#include "common/map/zone_type.h"


namespace ServerOp {

struct SubzoneMap {
    SubzoneID id;
    std::vector<LayerInfo> layers;

    SubzoneMap(const SubzoneID& id, std::vector<LayerInfo>&& layers):
            id(id), layers(std::move(layers)) {}
};

struct ZoneMap {
    ZoneType type;
    uint16_t width;
    uint16_t height;
    std::vector<SubzoneMap> subzones;

    ZoneMap(const ZoneType& type, const uint16_t& width, const uint16_t& height,
            std::vector<SubzoneMap>&& subzones):
            type(type), width(width), height(height), subzones(std::move(subzones)) {}
};

struct WorldMapDTO {
    std::vector<ZoneMap> all_zones;

    explicit WorldMapDTO(std::vector<ZoneMap>&& all_zones): all_zones(std::move(all_zones)) {}
};
}  // namespace ServerOp

#endif  // __WORLD_MAP_SERVER_H__
