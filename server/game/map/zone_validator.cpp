#include "zone_validator.h"

#include <stdexcept>

#include "../../../common/map/tile_type.h"
#include "../../../common/map/zone_type.h"


bool ZoneValidator::is_valid(const Zone& zone) const {
    switch (zone.get_type()) {
        case (ZoneType::FARM): {
            return is_valid_farm(zone);
        }
        case (ZoneType::HOUSE): {
            return is_valid_house(zone);
        }
        case (ZoneType::DUNGEON): {
            return is_valid_dungeon(zone);
        }
        case (ZoneType::VILLAGE): {
            return is_valid_village(zone);
        }
        default: {
            throw std::runtime_error("Error: Zona desconocida (no se conoce que tipo de zona es)");
        }
    }
}


bool ZoneValidator::is_valid_farm(const Zone& zone) const {
    bool has_farmland = zone.has_element(TileType::FARMLAND);

    return has_farmland;
}

bool ZoneValidator::is_valid_house(const Zone& zone) const {
    bool has_bed = zone.has_element(TileType::BED);
    bool has_door = zone.has_element(TileType::DOOR);

    return has_bed && has_door;
}

bool ZoneValidator::is_valid_dungeon(const Zone& zone) const {
    // Reglas de la dungeon para que la zona sea valida
    bool has_door = zone.has_element(TileType::DOOR);
    return has_door;
}

bool ZoneValidator::is_valid_village(const Zone& zone) const {
    // Reglas de la aldea para que sea valida
    return true;
}
