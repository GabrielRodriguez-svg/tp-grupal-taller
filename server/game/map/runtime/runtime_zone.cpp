#include "runtime_zone.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <utility>

#include "common/map/zone_type.h"

#include "runtime_subzone.h"


RuntimeZone::RuntimeZone(const ZoneType& type,
                         std::map<SubzoneID, RuntimeSubzone>&& runtime_subzones):
        type(type), runtime_subzones(std::move(runtime_subzones)) {}

ZoneType RuntimeZone::get_type() const { return type; }

RuntimeSubzone& RuntimeZone::get_subzone() { return get_subzone(0); }

const RuntimeSubzone& RuntimeZone::get_subzone() const { return get_subzone(0); }

RuntimeSubzone& RuntimeZone::get_subzone(const SubzoneID& subzone) {
    return runtime_subzones.at(subzone);
}

const RuntimeSubzone& RuntimeZone::get_subzone(const SubzoneID& subzone) const {
    return runtime_subzones.at(subzone);
}


std::vector<std::pair<SubzoneID, TileRuntimeInfo>> RuntimeZone::advance_day() {
    std::vector<std::pair<SubzoneID, TileRuntimeInfo>> changed_tiles;
    for (auto& [id, subzone]: runtime_subzones) {
        auto subzone_tiles = subzone.advance_day();
        std::transform(subzone_tiles.begin(), subzone_tiles.end(),
                       std::back_inserter(changed_tiles), [id](const TileRuntimeInfo& tile) {
                           return std::pair{id, tile};
                       });
    }
    return changed_tiles;
}
