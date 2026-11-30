#include "runtime_map.h"

#include <cstdint>
#include <map>
#include <tuple>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/map/zone_type.h"
#include "server/game/map/runtime/runtime_subzone.h"
#include "server/game/map/runtime/runtime_zone.h"

constexpr uint16_t FARM_SUBZONE = 0;
constexpr uint16_t HOUSE_SUBZONE = 0;
constexpr uint16_t VILLAGE_SUBZONE = 0;
constexpr uint16_t COMMUNITY_CENTER_SUBZONE = 0;


RuntimeMap::RuntimeMap(std::map<ZoneType, RuntimeZone>&& runtime_zones):
        runtime_zones(std::move(runtime_zones)) {}


RuntimeSubzone& RuntimeMap::subzone(const ZoneType& zone, const SubzoneID& subzone) {
    return runtime_zones.at(zone).get_subzone(subzone);
}

const RuntimeSubzone& RuntimeMap::subzone(const ZoneType& zone, const SubzoneID& subzone) const {
    return runtime_zones.at(zone).get_subzone(subzone);
}


RuntimeZone& RuntimeMap::get_zone(const ZoneType& zone) { return runtime_zones.at(zone); }

const RuntimeZone& RuntimeMap::get_zone(const ZoneType& zone) const {
    return runtime_zones.at(zone);
}

bool RuntimeMap::has_zone(const ZoneType& zone) const { return runtime_zones.contains(zone); }

std::vector<std::tuple<ZoneType, SubzoneID, TileRuntimeInfo>> RuntimeMap::advance_day() {
    std::vector<std::tuple<ZoneType, SubzoneID, TileRuntimeInfo>> changed_tiles;
    for (auto& [type, zone]: runtime_zones) {
        for (auto& [subzone_id, tile]: zone.advance_day()) {
            changed_tiles.emplace_back(type, subzone_id, std::move(tile));
        }
    }
    return changed_tiles;
}


RuntimeSubzone& RuntimeMap::farm() { return subzone(ZoneType::FARM, FARM_SUBZONE); }

RuntimeSubzone& RuntimeMap::house() { return subzone(ZoneType::HOUSE, HOUSE_SUBZONE); }

RuntimeSubzone& RuntimeMap::community_center() {
    return subzone(ZoneType::COMUNITY_CENTER, COMMUNITY_CENTER_SUBZONE);
}

RuntimeSubzone& RuntimeMap::village() { return subzone(ZoneType::VILLAGE, VILLAGE_SUBZONE); }

RuntimeSubzone& RuntimeMap::dungeon(const uint8_t level) {
    return subzone(ZoneType::DUNGEON, level);
}

const RuntimeSubzone& RuntimeMap::farm() const { return subzone(ZoneType::FARM, FARM_SUBZONE); }

const RuntimeSubzone& RuntimeMap::house() const { return subzone(ZoneType::HOUSE, HOUSE_SUBZONE); }

const RuntimeSubzone& RuntimeMap::community_center() const {
    return subzone(ZoneType::COMUNITY_CENTER, COMMUNITY_CENTER_SUBZONE);
}

const RuntimeSubzone& RuntimeMap::village() const {
    return subzone(ZoneType::VILLAGE, VILLAGE_SUBZONE);
}

const RuntimeSubzone& RuntimeMap::dungeon(const uint8_t level) const {
    return subzone(ZoneType::DUNGEON, level);
}
