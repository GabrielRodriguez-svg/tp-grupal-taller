#include "zone.h"

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "common/map/layer_info.h"
#include "common/map/layer_type.h"
#include "common/map/zone_type.h"
#include "server/game/map/subzone.h"
#include "server/game/map/tile.h"

Zone::Zone(const ZoneType type, std::map<SubzoneID, SubZone>&& subzones):
        type(type), subzones(std::move(subzones)) {}

ZoneType Zone::get_type() const { return type; }

const Dimension& Zone::get_dimensions() const { return get_dimensions(0); }

const Dimension& Zone::get_dimensions(const SubzoneID& subzone_id) const {
    return subzones.at(subzone_id).get_dimensions();
}

const SubZone& Zone::get_subzone(const SubzoneID& subzone_id) const {
    return subzones.at(subzone_id);
}

std::vector<const SubZone*> Zone::get_all_subzones() const {
    std::vector<const SubZone*> all_subzones{};

    for (const auto& [id, subzone]: subzones) {
        all_subzones.emplace_back(&subzone);
    }

    return all_subzones;
}

bool Zone::is_in_range(const uint16_t x, const uint16_t y) const { return is_in_range(0, x, y); }

bool Zone::is_in_range(const SubzoneID& subzone_id, const uint16_t x, const uint16_t y) const {
    const auto& dimensions = get_dimensions(subzone_id);
    return x < dimensions.get_width() && y < dimensions.get_height();
}

std::vector<LayerInfo> Zone::get_all_tiles() const { return get_all_tiles(0); }

std::vector<LayerInfo> Zone::get_all_tiles(const SubzoneID& subzone) const {
    return subzones.at(subzone).get_all_layers_with_tiles();
}

const Tile& Zone::get_tile(const SubzoneID& id, const LayerType layer_type, const uint32_t x,
                           const uint32_t y) const {
    return subzones.at(id)
            .get_layer(layer_type)
            .get_tile(x, y, subzones.at(id).get_dimensions().get_width());
}
