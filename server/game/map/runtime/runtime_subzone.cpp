#include "runtime_subzone.h"

#include <cstdint>
#include <variant>

#include "runtime_tile.h"

RuntimeSubzone::RuntimeSubzone(const SubzoneID& subzone,
                               std::map<TilePosition, RuntimeTile>&& runtime_content):
        id(subzone), runtime_content(std::move(runtime_content)) {}

SubzoneID RuntimeSubzone::get_id() const { return id; }

bool RuntimeSubzone::set_tile_content(const TilePosition& position, TileContent&& content) {
    auto& runtime_tile = runtime_content.at(position);

    // si el contentido está vacío o el contenido del tile ya está ocupado
    // no se puede setear el content
    if (!std::holds_alternative<std::monostate>(content) ||
        std::holds_alternative<std::monostate>(runtime_tile.content)) {

        // si es planta y el tile no está trabajada no se puede ubicar
        if (std::holds_alternative<Plant>(runtime_tile.content)) {
            if (!runtime_tile.tilled) {
                return false;
            }
        }

        // ya se pasaron todos los casos, entonces se puede ubicar el content en el tile
        runtime_tile.content = std::move(content);
        return true;
    }
    return false;
}

bool RuntimeSubzone::remove_tile_content(const TilePosition& position) {
    auto& runtime_tile = runtime_content.at(position);
    if (!std::holds_alternative<std::monostate>(runtime_tile.content)) {
        runtime_tile.content.emplace<std::monostate>();
        return true;
    }
    return false;
}

void RuntimeSubzone::till(const TilePosition& position) {
    auto& runtime_tile = runtime_content.at(position);
    if (!runtime_tile.tilled) {
        runtime_tile.tilled = true;
    }
}

bool RuntimeSubzone::is_tilled(const TilePosition& position) const {
    const auto& runtime_tile = runtime_content.at(position);
    return runtime_tile.tilled;
}

RuntimeTile& RuntimeSubzone::get_tile(const TilePosition& position) {
    return runtime_content.at(position);
}

const RuntimeTile& RuntimeSubzone::get_tile(const TilePosition& position) const {
    return runtime_content.at(position);
}


std::vector<std::pair<const TilePosition*, const RuntimeTile*>> RuntimeSubzone::get_tiles() const {
    std::vector<std::pair<const TilePosition*, const RuntimeTile*>> tiles_{};

    for (const auto& [pos, tile]: runtime_content) {
        tiles_.emplace_back(std::make_pair(&pos, &tile));
    }

    return tiles_;
}

std::vector<Plant*> RuntimeSubzone::get_all_plants() {
    // todas las plantas de la zona (si es que tiene)
    std::vector<Plant*> all_plants{};

    for (const auto& [pos, info]: runtime_content) {
        if (auto* plant = std::get_if<Plant>(&info.content)) {
            all_plants.emplace_back(plant);
        }
    }
    return all_plants;
}

std::vector<TileRuntimeInfo> RuntimeSubzone::list_tiles_with_content(
        int current_time_minutes) const {
    std::vector<TileRuntimeInfo> tiles_list{};

    for (const auto& [pos, info]: runtime_content) {

        ContentType type = ContentType::NONE;
        uint8_t sub_type = 0x00;
        uint8_t grow_state = 0x00;
        uint8_t flags = static_cast<uint8_t>(TileFlags::TILE_FLAG_NONE);

        if (const auto* plant = std::get_if<Plant>(&info.content)) {

            type = ContentType::PLANT;
            sub_type = static_cast<uint8_t>(plant->get_type());
            grow_state =
                    static_cast<uint8_t>(plant->growth_stage());  // verificar si el caso 0 es NONE

            if (info.tilled) {
                flags |= static_cast<uint8_t>(TileFlags::TILE_FLAG_TILLED);
            }

            if (plant->needs_water(current_time_minutes)) {
                flags |= static_cast<uint8_t>(TileFlags::TILE_FLAG_NEEDS_WATER);
            } else {
                flags |= static_cast<uint8_t>(TileFlags::TILE_FLAG_WATERED);
            }

            if (plant->ready_to_harvest()) {
                flags |= static_cast<uint8_t>(TileFlags::TILE_FLAG_READY_TO_HARVEST);
            }


        } else if (const auto* decoration = std::get_if<PlacedDecoration>(&info.content)) {
            type = ContentType::DECORATION;
            sub_type = static_cast<uint8_t>(decoration->get_type());

        } else if (const auto* ore = std::get_if<Ore>(&info.content)) {
            type = ContentType::ORE;
            sub_type = static_cast<uint8_t>(ore->type);
        }

        auto info_tile = TileRuntimeInfo{.x_tile_position = pos.get_x(),
                                         .y_tile_position = pos.get_y(),
                                         .type = type,
                                         .sub_type = sub_type,
                                         .grow_state = grow_state,
                                         .flags = flags};


        tiles_list.emplace_back(info_tile);
    }

    return tiles_list;
}
