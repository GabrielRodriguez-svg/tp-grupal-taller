#include "runtime_zone.h"


RuntimeZone::RuntimeZone(const ZoneType& type,
                         std::map<SubzoneID, RuntimeSubzone>&& runtime_subzones):
        type(type), runtime_subzones(std::move(runtime_subzones)) {}

ZoneType RuntimeZone::get_type() const { return type; }


std::vector<TileRuntimeInfo> RuntimeZone::get_tiles_info() const { return get_tiles_info(0); }

std::vector<TileRuntimeInfo> RuntimeZone::get_tiles_info(const SubzoneID& subzone) const {
    const auto& subzone_ = runtime_subzones.at(subzone);
    return subzone_.list_tiles_with_content();
}

bool RuntimeZone::water_plant(const TilePosition& position, int now) {
    return water_plant(position, 0, now);
}

bool RuntimeZone::water_plant(const TilePosition& position, const SubzoneID& subzone, int now) {
    auto& subzone_ = runtime_subzones.at(subzone);
    auto& tile_ = subzone_.get_tile(position);
    if (auto* plant = std::get_if<Plant>(&tile_.content)) {
        if (!plant->needs_water(now)) {
            // si ya está regada, no hace falta regar de nuevo
            return false;
        }

        // la regamos
        return plant->water(now);
    }

    // no tiene planta, entonces no se pudo regar
    return false;
}

void RuntimeZone::advance_day() {
    for (auto& [id, subzone]: runtime_subzones) {
        auto plants = subzone.get_all_plants();
        for (auto& plant: plants) {
            plant->advance_day();
        }
    }
}
