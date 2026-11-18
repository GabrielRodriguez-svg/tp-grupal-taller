#include "runtime_map.h"

RuntimeMap::RuntimeMap(std::map<ZoneType, RuntimeZone>&& runtime_zones):
        runtime_zones(std::move(runtime_zones)) {}


RuntimeZone& RuntimeMap::get_zone(const ZoneType& zone) { return runtime_zones.at(zone); }

const RuntimeZone& RuntimeMap::get_zone(const ZoneType& zone) const {
    return runtime_zones.at(zone);
}

void RuntimeMap::advance_day() {
    for (auto& [type, zone]: runtime_zones) {
        zone.advance_day();
    }
}
