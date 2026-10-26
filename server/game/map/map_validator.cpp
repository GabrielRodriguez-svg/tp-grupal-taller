#include "map_validator.h"

#include "zone_type.h"


bool MapValidator::is_valid(const std::map<ZoneType, Zone>& zones) const {
    bool has_farm = zones.find(ZoneType::FARM) != zones.end();
    if (not has_farm) {
        return false;
    }
    bool has_house_farm = zones.find(ZoneType::HOUSE) != zones.end();
    if (not has_house_farm) {
        return false;
    }
    bool has_dungeon = zones.find(ZoneType::DUNGEON) != zones.end();
    if (not has_dungeon) {
        return false;
    }
    bool has_village = zones.find(ZoneType::VILLAGE) != zones.end();
    if (not has_village) {
        return false;
    }

    return true;
}
