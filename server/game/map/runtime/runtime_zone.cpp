#include "runtime_zone.h"

#include "runtime_subzone.h"


RuntimeZone::RuntimeZone(const ZoneType& type,
                         std::map<SubzoneID, RuntimeSubzone>&& runtime_subzones):
        type(type), runtime_subzones(std::move(runtime_subzones)) {}

ZoneType RuntimeZone::get_type() const { return type; }

const RuntimeSubzone& RuntimeZone::get_subzone() const { return get_subzone(0); }

const RuntimeSubzone& RuntimeZone::get_subzone(const SubzoneID& subzone) const {
    return runtime_subzones.at(subzone);
}


void RuntimeZone::till(const TilePosition& position) { runtime_subzones.at(0).till(position); }

bool RuntimeZone::is_tilled(const TilePosition& position) {
    return runtime_subzones.at(0).is_tilled(position);
}

bool RuntimeZone::has_plant(const TilePosition& position) const {
    auto& tile_ = runtime_subzones.at(0).get_tile(position);
    if (!tile_.tilled) {
        return false;
    }
    if (!std::holds_alternative<Plant>(tile_.content)) {
        return false;
    }
    return true;
}


bool RuntimeZone::set_tile_content(const TilePosition& position, TileContent&& content) {
    return set_tile_content(position, 0, std::move(content));
}

bool RuntimeZone::set_tile_content(const TilePosition& position, const SubzoneID& subzone,
                                   TileContent&& content) {
    return runtime_subzones.at(subzone).set_tile_content(position, std::move(content));
}

std::vector<TileRuntimeInfo> RuntimeZone::get_tiles_info(int current_time_minutes) const {
    return get_tiles_info(0, current_time_minutes);
}

std::vector<TileRuntimeInfo> RuntimeZone::get_tiles_info(const SubzoneID& subzone,
                                                         int current_time_minutes) const {
    const auto& subzone_ = runtime_subzones.at(subzone);
    return subzone_.list_tiles_with_content(current_time_minutes);
}

void RuntimeZone::water_plant(const TilePosition& position, int now) {
    auto& subzone_ = runtime_subzones.at(0);
    auto& tile_ = subzone_.get_tile(position);
    if (auto* plant = std::get_if<Plant>(&tile_.content)) {
        if (plant->needs_water(now)) {
            // la regamos
            plant->water(now);
        }
    }
}

bool RuntimeZone::needs_water(const TilePosition& position, int now) const {

    auto& tile_ = runtime_subzones.at(0).get_tile(position);

    if (const auto* plant = std::get_if<Plant>(&tile_.content)) {
        return plant->needs_water(now);
    }

    // si no tiene planta, retorna false; pero dado que es poco probable
    // ya que se recibe una posicion con una planta válida, entonces es para llenar el caso
    return false;
}


std::unique_ptr<Crop> RuntimeZone::harvest(const TilePosition& position, int now, double luck) {
    auto& subzone = runtime_subzones.at(0);
    auto& tile_ = subzone.get_tile(position);

    if (auto* plant = std::get_if<Plant>(&tile_.content)) {
        auto crop = plant->harvest(now, luck);

        bool finished = plant->is_finished();
        if (finished) {
            subzone.remove_tile_content(position);
        }

        return crop;
    }

    // este caso es poco probable que pase, ya que la pre-condición 
    // lo evita
    return nullptr;
}


void RuntimeZone::advance_day() {
    for (auto& [id, subzone]: runtime_subzones) {
        auto plants = subzone.get_all_plants();
        for (auto& plant: plants) {
            plant->advance_day();
        }
    }
}
