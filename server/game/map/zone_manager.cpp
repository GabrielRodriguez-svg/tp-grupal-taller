#include "zone_manager.h"

#include <utility>

#include "zone_type.h"

ZoneManager::ZoneManager(std::map<Identifier, Zone>&& zones): zones(std::move(zones)) {}


const Zone& ZoneManager::get_zone(const ZoneType& zone_type, const Level& level) const {
    auto pair = std::make_pair(zone_type, level);
    const auto& zone = zones.at(pair);
    // throw if is necessary
    return zone;
}
