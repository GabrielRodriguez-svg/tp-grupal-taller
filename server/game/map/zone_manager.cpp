#include "zone_manager.h"

#include <map>
#include <utility>
#include <vector>

#include "common/map/zone_type.h"
#include "server/game/map/zone.h"

ZoneManager::ZoneManager(std::map<ZoneType, Zone>&& zones): zones(std::move(zones)) {}


const Zone& ZoneManager::get_zone(const ZoneType& zone_type) const {
    const auto& zone = zones.at(zone_type);
    // throw if is necessary
    return zone;
}

std::vector<const Zone*> ZoneManager::get_zones() const {
    std::vector<const Zone*> all_zones{};

    for (const auto& [type, zone]: zones) {
        all_zones.emplace_back(&zone);
    }
    return all_zones;
}
