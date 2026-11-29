#include "runtime_map.h"

#include <cstdint>

#include "common/map/zone_type.h"

constexpr uint16_t FARM_SUBZONE = 0;
constexpr uint16_t HOUSE_SUBZONE = 0;
constexpr uint16_t VILLAGE_SUBZONE = 0;
constexpr uint16_t COMMUNITY_CENTER_SUBZONE = 0;


RuntimeMap::RuntimeMap(std::map<ZoneType, RuntimeZone>&& runtime_zones):
        runtime_zones(std::move(runtime_zones)) {}


RuntimeSubzone& RuntimeMap::subzone(const ZoneType& zone, const SubzoneID& subzone) {
    return runtime_zones.at(zone).get_subzone(subzone);
}


RuntimeZone& RuntimeMap::get_zone(const ZoneType& zone) { return runtime_zones.at(zone); }

const RuntimeZone& RuntimeMap::get_zone(const ZoneType& zone) const {
    return runtime_zones.at(zone);
}

void RuntimeMap::advance_day() {
    for (auto& [type, zone]: runtime_zones) {
        zone.advance_day();
    }
}


RuntimeSubzone& RuntimeMap::farm() { return subzone(ZoneType::FARM, FARM_SUBZONE); }

RuntimeSubzone& RuntimeMap::house() { return subzone(ZoneType::HOUSE, HOUSE_SUBZONE); }

RuntimeSubzone& RuntimeMap::community_center() {
    return subzone(ZoneType::COMUNITY_CENTER, COMMUNITY_CENTER_SUBZONE);
}

RuntimeSubzone& RuntimeMap::village() {
    return subzone(ZoneType::VILLAGE, COMMUNITY_CENTER_SUBZONE);
}

RuntimeSubzone& RuntimeMap::dungeon(const uint8_t level) {
    return subzone(ZoneType::DUNGEON, level);
}
