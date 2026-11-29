#include "runtime_subzone.h"

#include <cstdint>
#include <variant>

#include "runtime_tile.h"

RuntimeSubzone::RuntimeSubzone(const SubzoneID& subzone,
                               std::map<TilePosition, RuntimeTile>&& runtime_content):
        id(subzone), runtime_content(std::move(runtime_content)) {}

TileRuntimeInfo RuntimeSubzone::get_tile_info(const TilePosition& pos, int now) const {
    const auto& info = runtime_content.at(pos);
    ContentType type = ContentType::NONE;
    uint8_t sub_type = 0x00;
    uint8_t grow_state = 0x00;
    uint8_t flags = static_cast<uint8_t>(TileFlags::TILE_FLAG_NONE);

    if (info.tilled) {
        flags |= static_cast<uint8_t>(TileFlags::TILE_FLAG_TILLED);
    }

    if (const auto* plant = std::get_if<Plant>(&info.content)) {

        type = ContentType::PLANT;
        sub_type = static_cast<uint8_t>(plant->get_type());
        grow_state = static_cast<uint8_t>(plant->growth_stage());  // verificar si el caso 0 es NONE

        if (plant->needs_water(now)) {
            flags |= static_cast<uint8_t>(TileFlags::TILE_FLAG_NEEDS_WATER);
        } else if (plant->is_watered(now)) {
            flags |= static_cast<uint8_t>(TileFlags::TILE_FLAG_WATERED);
        }

        if (plant->ready_to_harvest()) {
            flags |= static_cast<uint8_t>(TileFlags::TILE_FLAG_READY_TO_HARVEST);
        }

    } else if (const auto* decoration = std::get_if<PlacedDecoration>(&info.content)) {
        type = ContentType::DECORATION;
        sub_type = static_cast<uint8_t>(decoration->get_type());

    } else if (const auto* ore = std::get_if<OreType>(&info.content)) {
        type = ContentType::ORE;
        sub_type = static_cast<uint8_t>(*ore);
    }

    return TileRuntimeInfo{.x_tile_position = pos.get_x(),
                           .y_tile_position = pos.get_y(),
                           .type = type,
                           .sub_type = sub_type,
                           .grow_state = grow_state,
                           .flags = flags};
}

std::vector<TileRuntimeInfo> RuntimeSubzone::get_tiles_info(int now) const {
    std::vector<TileRuntimeInfo> tiles_list{};
    for (const auto& [pos, _]: runtime_content) {
        auto info = get_tile_info(pos, now);

        // el protocolo lista solo los tiles con contenido dinamico:
        // los vacios y sin flags no se mandan
        if (info.type == ContentType::NONE &&
            info.flags == static_cast<uint8_t>(TileFlags::TILE_FLAG_NONE)) {
            continue;
        }
        tiles_list.emplace_back(info);
    }
    return tiles_list;
}

/* ---- terreno y contenido ---- */

bool RuntimeSubzone::till(const TilePosition& position) {
    auto& runtime_tile = runtime_content.at(position);
    if (runtime_tile.tilled) {
        return false;
    }
    runtime_tile.tilled = true;
    return true;
}

bool RuntimeSubzone::is_tilled(const TilePosition& position) const {
    const auto& runtime_tile = runtime_content.at(position);
    return runtime_tile.tilled;
}

bool RuntimeSubzone::set_tile_content(const TilePosition& position, TileContent&& content) {
    auto& runtime_tile = runtime_content.at(position);

    // no se puede ubicar contenido vacío
    if (std::holds_alternative<std::monostate>(content)) {
        return false;
    }

    // no se puede sobre un tile ocupado
    if (!std::holds_alternative<std::monostate>(runtime_tile.content)) {
        return false;
    }

    // una planta solo se puede ubicar en tierra arada
    if (std::holds_alternative<Plant>(content) && !runtime_tile.tilled) {
        return false;
    }

    runtime_tile.content = std::move(content);
    return true;
}

bool RuntimeSubzone::remove_tile_content(const TilePosition& position) {
    auto& runtime_tile = runtime_content.at(position);
    if (!std::holds_alternative<std::monostate>(runtime_tile.content)) {
        runtime_tile.content.emplace<std::monostate>();
        return true;
    }
    return false;
}

/* ---- plantas ---- */

bool RuntimeSubzone::has_plant(const TilePosition& position) const {
    const auto& tile = get_tile(position);
    return std::holds_alternative<Plant>(tile.content);
}

bool RuntimeSubzone::water_plant(const TilePosition& position, int now) {
    auto& tile = get_tile(position);
    if (auto* plant = std::get_if<Plant>(&tile.content)) {
        if (plant->needs_water(now)) {
            return plant->water(now);
        }
    }
    return false;
}

std::unique_ptr<Crop> RuntimeSubzone::harvest(const TilePosition& position, int now, double luck) {
    auto& tile = get_tile(position);
    if (auto* plant = std::get_if<Plant>(&tile.content)) {
        auto crop = plant->harvest(now, luck);
        if (plant->is_finished()) {
            remove_tile_content(position);  // OJO: invalida `plant`, no lo uses después
        }
        return crop;
    }
    return nullptr;
}

// TODO (nuevos): dependen de como guardes el ultimo estado reportado de cada planta
// std::vector<TileRuntimeInfo> RuntimeSubzone::update_plants(int now);
// std::vector<TileRuntimeInfo> RuntimeSubzone::advance_day();

/* ---- guardado ---- */

std::vector<std::pair<const TilePosition*, const RuntimeTile*>> RuntimeSubzone::get_tiles() const {
    std::vector<std::pair<const TilePosition*, const RuntimeTile*>> tiles_{};

    for (const auto& [pos, tile]: runtime_content) {
        tiles_.emplace_back(std::make_pair(&pos, &tile));
    }

    return tiles_;
}

/* ---- privados ---- */

RuntimeTile& RuntimeSubzone::get_tile(const TilePosition& position) {
    return runtime_content.at(position);
}

const RuntimeTile& RuntimeSubzone::get_tile(const TilePosition& position) const {
    return runtime_content.at(position);
}
