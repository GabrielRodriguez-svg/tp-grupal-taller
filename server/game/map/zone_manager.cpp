#include "zone_manager.h"

ZoneManager::ZoneManager(std::map<ZoneType, Zone>&& zones): zones(std::move(zones)) {}


const Zone& ZoneManager::get_zone(const ZoneType& zone_type) const {
    const auto& zone = zones.at(zone_type);
    // throw if is necessary
    return zone;
}
