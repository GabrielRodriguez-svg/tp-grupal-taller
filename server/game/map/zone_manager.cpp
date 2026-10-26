#include "zone_manager.h"

#include "zone_type.h"

ZoneManager::ZoneManager(std::map<ZoneType, Zone>&& zones): zones(std::move(zones)) {}


const Zone& ZoneManager::get_zone(const ZoneType& zone_type) const { return zones.at(zone_type); }
