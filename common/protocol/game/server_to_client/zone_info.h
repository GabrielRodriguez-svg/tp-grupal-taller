#ifndef __ZONE_INFO_MSG_H__
#define __ZONE_INFO_MSG_H__

#include <cstdint>
#include <utility>
#include <vector>

#include "../../../constants.h"
#include "../../../map/layer_info.h"
#include "../../../map/zone_type.h"
#include "../game_operations.h"

namespace ServerOp {
struct ZoneInfoDTO {
    ZoneType zone_type;
    SubzoneID subzone;
    uint16_t width;
    uint16_t height;
    std::vector<LayerInfo> layers;

    ZoneInfoDTO(const ZoneType& zone, const SubzoneID& subzone, const uint16_t& width,
                const uint16_t& height, std::vector<LayerInfo>&& layers):
            zone_type(zone),
            subzone(subzone),
            width(width),
            height(height),
            layers(std::move(layers)) {}
};
}  // namespace ServerOp

#endif  // __ZONE_INFO_MSG_H__
