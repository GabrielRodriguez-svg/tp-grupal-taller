#include "zone_loader.h"

#include <cstdint>
#include <exception>
#include <filesystem>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/loader/json_manager.h"
#include "common/loader/loader_constants.h"
#include "common/loader/trigger_target.h"
#include "common/map/layer_type.h"
#include "common/map/tile_type.h"
#include "common/map/zone_type.h"
#include "common/printer.h"
#include "common/tile_codec.h"
#include "server/game/map/layer.h"
#include "server/game/map/subzone.h"
#include "server/game/map/tile.h"
#include "server/game/map/tile_position.h"
#include "server/game/map/zone.h"

namespace {

const json& required_field(const json& object, std::string_view key, const std::string& context) {
    if (!object.is_object() || !object.contains(key)) {
        throw std::runtime_error(context + ": falta el campo obligatorio " + std::string(key));
    }
    return object.at(key);
}

uint64_t read_nonnegative_integer(const json& value, const std::string& field, uint64_t maximum) {
    if (!value.is_number_integer()) {
        throw std::runtime_error(field + " debe ser un entero");
    }

    uint64_t result = 0;
    if (value.is_number_unsigned()) {
        result = value.get<uint64_t>();
    } else {
        const auto signed_value = value.get<int64_t>();
        if (signed_value < 0) {
            throw std::runtime_error(field + " no puede ser negativo");
        }
        result = static_cast<uint64_t>(signed_value);
    }
    if (result > maximum) {
        throw std::runtime_error(field + " excede el rango permitido");
    }
    return result;
}

}  // namespace

ZoneLoader::ZoneLoader(JsonManager& manager, Printer& printer, const TileCodec& tile_codec):
        manager(manager), printer(printer), tile_codec(tile_codec) {}


std::vector<Tile> ZoneLoader::obtain_tiles(const json& tiles_json, uint32_t width, uint32_t height,
                                           SubzoneID subzone, size_t layer,
                                           uint32_t format_version) {
    std::vector<Tile> tiles{};
    if (!tiles_json.is_array() || tiles_json.size() != height) {
        throw std::runtime_error("subzona " + std::to_string(subzone) + ", capa " +
                                 std::to_string(layer) + ": cantidad de filas distinta a height");
    }

    for (size_t y = 0; y < tiles_json.size(); ++y) {
        const auto& row = tiles_json.at(y);
        if (!row.is_array() || row.size() != width) {
            throw std::runtime_error("subzona " + std::to_string(subzone) + ", capa " +
                                     std::to_string(layer) + ", fila " + std::to_string(y) +
                                     ": cantidad de tiles distinta a width");
        }

        for (size_t x = 0; x < row.size(); ++x) {
            const auto& tile = row.at(x);
            if (format_version >= 5) {
                if (!tile.is_string()) {
                    throw std::runtime_error("subzona " + std::to_string(subzone) + ", capa " +
                                             std::to_string(layer) + ", tile (" +
                                             std::to_string(x) + "," + std::to_string(y) +
                                             "): se esperaba una referencia string");
                }

                const auto reference = tile.get<std::string>();
                try {
                    const auto id = tile_codec.encode(reference);
                    const auto separator = reference.find(':');
                    const bool farm_land = separator != std::string::npos &&
                                           reference.substr(0, separator) == "farm_land";
                    tiles.emplace_back(Tile(id, farm_land));
                } catch (const std::exception& error) {
                    throw std::runtime_error("subzona " + std::to_string(subzone) + ", capa " +
                                             std::to_string(layer) + ", tile (" +
                                             std::to_string(x) + "," + std::to_string(y) +
                                             "), referencia '" + reference + "': " + error.what());
                }
            } else {
                const auto tile_type_value = read_nonnegative_integer(
                        tile,
                        "subzona " + std::to_string(subzone) + ", capa " + std::to_string(layer) +
                                ", tile (" + std::to_string(x) + "," + std::to_string(y) + ")",
                        static_cast<uint8_t>(TileType::COUNT) - 1);
                tiles.emplace_back(Tile(static_cast<TileType>(tile_type_value)));
            }
        }
    }

    return tiles;
}

std::vector<uint8_t> ZoneLoader::obtain_collision(const json& subzone_json, uint32_t width,
                                                  uint32_t height, SubzoneID subzone) {
    if (!subzone_json.contains(collision_json_key)) {
        throw std::runtime_error("subzona " + std::to_string(subzone) +
                                 ": falta el campo obligatorio collision");
    }
    const auto& collision_json = subzone_json.at(collision_json_key);
    if (!collision_json.is_array() || collision_json.size() != height) {
        throw std::runtime_error("subzona " + std::to_string(subzone) +
                                 ": cantidad de filas de collision distinta a height");
    }

    std::vector<uint8_t> collision;
    collision.reserve(static_cast<size_t>(width) * height);
    for (size_t y = 0; y < collision_json.size(); ++y) {
        const auto& row = collision_json.at(y);
        if (!row.is_string()) {
            throw std::runtime_error("subzona " + std::to_string(subzone) + ", fila " +
                                     std::to_string(y) + " de collision: se esperaba un string");
        }

        const auto row_text = row.get<std::string>();
        if (row_text.size() != width) {
            throw std::runtime_error("subzona " + std::to_string(subzone) + ", fila " +
                                     std::to_string(y) +
                                     " de collision: longitud distinta a width");
        }

        for (size_t x = 0; x < row_text.size(); ++x) {
            const char cell = row_text[x];
            if (cell != '0' && cell != '1') {
                throw std::runtime_error("subzona " + std::to_string(subzone) + ", collision en (" +
                                         std::to_string(x) + "," + std::to_string(y) +
                                         "): el valor debe ser '0' o '1'");
            }
            collision.push_back(static_cast<uint8_t>(cell == '1'));
        }
    }

    return collision;
}

std::vector<PrefabPlacement> ZoneLoader::obtain_prefab_placements(const json& subzone_json,
                                                                  uint32_t width, uint32_t height,
                                                                  SubzoneID subzone,
                                                                  size_t layer_count) {
    if (!subzone_json.contains(prefab_placements_json_key)) {
        throw std::runtime_error("subzona " + std::to_string(subzone) +
                                 ": falta el campo obligatorio prefabPlacements");
    }
    const auto& placements_json = subzone_json.at(prefab_placements_json_key);
    if (!placements_json.is_array()) {
        throw std::runtime_error("subzona " + std::to_string(subzone) +
                                 ": prefabPlacements debe ser un array");
    }

    std::vector<PrefabPlacement> placements;
    placements.reserve(placements_json.size());
    for (size_t index = 0; index < placements_json.size(); ++index) {
        const auto& placement_json = placements_json.at(index);
        const auto context =
                "subzona " + std::to_string(subzone) + ", placement " + std::to_string(index);
        if (!placement_json.is_object()) {
            throw std::runtime_error(context + ": se esperaba un objeto");
        }
        for (const auto key:
             {layer_json_key, prefab_id_json_key, tileset_id_json_key, x_json_key, y_json_key}) {
            if (!placement_json.contains(key)) {
                throw std::runtime_error(context + ": falta el campo obligatorio " +
                                         std::string(key));
            }
        }

        const auto layer =
                read_nonnegative_integer(placement_json.at(layer_json_key), context + ", layer",
                                         std::numeric_limits<uint8_t>::max());
        const auto x = read_nonnegative_integer(placement_json.at(x_json_key), context + ", x",
                                                std::numeric_limits<uint16_t>::max());
        const auto y = read_nonnegative_integer(placement_json.at(y_json_key), context + ", y",
                                                std::numeric_limits<uint16_t>::max());

        if (layer >= layer_count) {
            throw std::runtime_error(context + ", layer " + std::to_string(layer) +
                                     ": indice de capa inexistente");
        }
        if (x >= width || y >= height) {
            throw std::runtime_error(context + ", coordenada (" + std::to_string(x) + "," +
                                     std::to_string(y) + ") fuera de la subzona");
        }

        const auto& prefab_id_json = placement_json.at(prefab_id_json_key);
        const auto& tileset_id_json = placement_json.at(tileset_id_json_key);
        if (!prefab_id_json.is_string() || prefab_id_json.get_ref<const std::string&>().empty()) {
            throw std::runtime_error(context + ", prefabId debe ser un string no vacio");
        }
        if (!tileset_id_json.is_string() || tileset_id_json.get_ref<const std::string&>().empty()) {
            throw std::runtime_error(context + ", tilesetId debe ser un string no vacio");
        }

        placements.push_back(PrefabPlacement{.layer = static_cast<uint8_t>(layer),
                                             .prefab_id = prefab_id_json.get<std::string>(),
                                             .tileset_id = tileset_id_json.get<std::string>(),
                                             .x = static_cast<uint16_t>(x),
                                             .y = static_cast<uint16_t>(y)});
    }
    return placements;
}

std::map<TilePosition, TriggerTarget> ZoneLoader::obtain_triggers(const json& j, uint32_t width,
                                                                  uint32_t height,
                                                                  SubzoneID subzone) {
    std::map<TilePosition, TriggerTarget> triggers{};

    if (!j.contains(triggers_json_key) || !j.at(triggers_json_key).is_array()) {
        throw std::runtime_error("subzona " + std::to_string(subzone) +
                                 ": triggers debe ser un array");
    }
    const auto& triggers_json = j.at(triggers_json_key);
    for (size_t index = 0; index < triggers_json.size(); ++index) {
        const auto& trigger_json = triggers_json.at(index);
        const auto context =
                "subzona " + std::to_string(subzone) + ", trigger " + std::to_string(index);
        if (!trigger_json.is_object() || !trigger_json.contains(to_json_key) ||
            !trigger_json.at(to_json_key).is_object()) {
            throw std::runtime_error(context + ": estructura invalida");
        }
        const auto& to_json = trigger_json.at(to_json_key);
        for (const auto key: {x_json_key, y_json_key}) {
            if (!trigger_json.contains(key)) {
                throw std::runtime_error(context + ": falta el campo " + std::string(key));
            }
        }
        for (const auto key: {type_json_key, subzone_json_key, x_json_key, y_json_key}) {
            if (!to_json.contains(key)) {
                throw std::runtime_error(context + ": falta to." + std::string(key));
            }
        }

        const auto x = read_nonnegative_integer(trigger_json.at(x_json_key), context + ", x",
                                                std::numeric_limits<uint16_t>::max());
        const auto y = read_nonnegative_integer(trigger_json.at(y_json_key), context + ", y",
                                                std::numeric_limits<uint16_t>::max());
        const auto zone_target =
                read_nonnegative_integer(to_json.at(type_json_key), context + ", to.type",
                                         static_cast<uint8_t>(ZoneType::COMUNITY_CENTER));
        const auto subzone_target =
                read_nonnegative_integer(to_json.at(subzone_json_key), context + ", to.subzone",
                                         std::numeric_limits<uint8_t>::max());
        const auto x_target = read_nonnegative_integer(to_json.at(x_json_key), context + ", to.x",
                                                       std::numeric_limits<uint16_t>::max());
        const auto y_target = read_nonnegative_integer(to_json.at(y_json_key), context + ", to.y",
                                                       std::numeric_limits<uint16_t>::max());

        if (x >= width || y >= height) {
            throw std::runtime_error(context + ", origen (" + std::to_string(x) + "," +
                                     std::to_string(y) + ") fuera de la subzona");
        }
        const auto inserted = triggers.emplace(TilePosition(x, y),
                                               TriggerTarget(static_cast<ZoneType>(zone_target),
                                                             static_cast<SubzoneID>(subzone_target),
                                                             TilePosition(x_target, y_target)));
        if (!inserted.second) {
            throw std::runtime_error(context + ": hay otro trigger en (" + std::to_string(x) + "," +
                                     std::to_string(y) + ")");
        }
    }

    return triggers;
}

std::optional<std::map<LayerType, Layer>> ZoneLoader::obtain_layers(const json& j,
                                                                    const SubzoneID& id_sbz,
                                                                    const ZoneType& zone_type,
                                                                    uint32_t width, uint32_t height,
                                                                    uint32_t format_version) {
    std::map<LayerType, Layer> layers_map{};
    const auto context = "subzona " + std::to_string(id_sbz) + " de zona " +
                         std::to_string(static_cast<int>(zone_type));
    const auto& layers_json = required_field(j, layers_json_key, context);
    if (!layers_json.is_array() || layers_json.size() > std::numeric_limits<uint8_t>::max()) {
        throw std::runtime_error(context + ": layers debe ser un array valido");
    }
    for (size_t layer_index = 0; layer_index < layers_json.size(); ++layer_index) {
        const auto& layer = layers_json.at(layer_index);
        const auto layer_context = context + ", capa " + std::to_string(layer_index);
        if (!layer.is_object()) {
            throw std::runtime_error(layer_context + ": cada capa debe ser un objeto");
        }
        const auto type_value = read_nonnegative_integer(
                required_field(layer, type_json_key, layer_context), layer_context + ", type",
                static_cast<uint8_t>(LayerType::EXTRA));
        const auto lay_type = static_cast<LayerType>(type_value);
        const auto& tiles_json = required_field(layer, tiles_json_key, layer_context);
        const auto& res_pair = layers_map.emplace(
                lay_type, Layer(lay_type, std::move(obtain_tiles(tiles_json, width, height, id_sbz,
                                                                 layer_index, format_version))));
        if (!res_pair.second) {
            printer.stderr(std::string("Layer duplicated: ") +
                           std::to_string(static_cast<int>(lay_type)) +
                           " at subzone: " + std::to_string(static_cast<int>(id_sbz)) +
                           " in zone: " + std::to_string(static_cast<int>(zone_type)));
            return std::nullopt;
        }
    }

    return layers_map;
}

std::optional<SubZone> ZoneLoader::obtain_subzone(const json& j, const ZoneType& zone_type,
                                                  uint32_t width, uint32_t height,
                                                  uint32_t format_version) {
    const auto subzone_value =
            read_nonnegative_integer(required_field(j, subzone_json_key, "subzona"), "subzone",
                                     std::numeric_limits<SubzoneID>::max());
    const auto subzone = static_cast<SubzoneID>(subzone_value);
    if (format_version >= 5) {
        width = read_nonnegative_integer(
                required_field(j, width_json_key, "subzona " + std::to_string(subzone)), "width",
                std::numeric_limits<uint16_t>::max());
        height = read_nonnegative_integer(
                required_field(j, height_json_key, "subzona " + std::to_string(subzone)), "height",
                std::numeric_limits<uint16_t>::max());
    }
    if (width == 0 || height == 0 || width > std::numeric_limits<uint16_t>::max() ||
        height > std::numeric_limits<uint16_t>::max()) {
        throw std::runtime_error("dimensiones invalidas en subzona " + std::to_string(subzone));
    }

    auto&& res_opt = obtain_layers(j, subzone, zone_type, width, height, format_version);
    if (!res_opt.has_value()) {
        printer.stderr(std::string(
                "Failed to obtain layers in subzone: " + std::to_string(static_cast<int>(subzone)) +
                " at zone: " + std::to_string(static_cast<int>(zone_type))));
        return std::nullopt;
    }

    std::vector<uint8_t> collision;
    std::vector<PrefabPlacement> prefab_placements;
    if (format_version >= 5) {
        collision = obtain_collision(j, width, height, subzone);
        prefab_placements =
                obtain_prefab_placements(j, width, height, subzone, j.at(layers_json_key).size());
    }

    auto&& triggers = obtain_triggers(j, width, height, subzone);
    return SubZone(subzone, std::move(res_opt.value()), std::move(triggers), width, height,
                   std::move(collision), std::move(prefab_placements));
}

std::optional<Zone> ZoneLoader::load_zone_from_path(const filesystem::path& zone_path) {
    try {
        const auto json_zone = manager.load_json_from_path(zone_path);

        std::map<SubzoneID, SubZone> subzones_for_zone{};

        if (!json_zone.is_object()) {
            throw std::runtime_error("el JSON de zona debe ser un objeto");
        }
        const auto format_version = read_nonnegative_integer(
                required_field(json_zone, format_version_json_key, "zona " + zone_path.string()),
                "format_version", std::numeric_limits<uint32_t>::max());
        if (format_version != 1 && format_version != 2 && format_version != 5 &&
            format_version != 6) {
            throw std::runtime_error("version de formato no soportada: " +
                                     std::to_string(format_version));
        }

        const auto type_value = read_nonnegative_integer(
                required_field(json_zone, type_json_key, "zona " + zone_path.string()), "type",
                static_cast<uint8_t>(ZoneType::COMUNITY_CENTER));
        const auto type_zone = static_cast<ZoneType>(type_value);
        uint32_t width = 0;
        uint32_t height = 0;
        if (format_version < 5) {
            width = read_nonnegative_integer(
                    required_field(json_zone, width_json_key, "zona " + zone_path.string()),
                    "width", std::numeric_limits<uint16_t>::max());
            height = read_nonnegative_integer(
                    required_field(json_zone, height_json_key, "zona " + zone_path.string()),
                    "height", std::numeric_limits<uint16_t>::max());
            if (width == 0 || height == 0) {
                throw std::runtime_error("dimensiones globales invalidas");
            }
        }

        const auto zone_context = "zona " + zone_path.string();
        const auto& subzones_json = required_field(json_zone, subzones_json_key, zone_context);
        if (!subzones_json.is_array() || subzones_json.empty()) {
            throw std::runtime_error("zona " + zone_path.string() +
                                     ": subzones debe ser un array no vacio");
        }

        for (const auto& subzone_json: subzones_json) {

            auto&& res_opt = obtain_subzone(subzone_json, type_zone, width, height, format_version);
            if (res_opt.has_value()) {
                const auto sub_id = res_opt.value().get_id();

                const auto res_par = subzones_for_zone.emplace(res_opt.value().get_id(),
                                                               std::move(res_opt.value()));
                if (!res_par.second) {
                    printer.stderr(
                            std::string("Subzone: ") + std::to_string(static_cast<int>(sub_id)) +
                            " duplicated at zone: " + std::to_string(static_cast<int>(type_zone)));
                    return std::nullopt;
                }

            } else {
                printer.stderr("Failed to obtain a subzone at zone with path: " +
                               zone_path.string());
                return std::nullopt;
            }
        }

        return Zone(type_zone, std::move(subzones_for_zone));

    } catch (const std::exception& e) {
        printer.stderr("Error al cargar zona " + zone_path.string() + ": " + e.what());
        return std::nullopt;
    } catch (...) {
        printer.stderr("An unknown error as ocurred");
        return std::nullopt;
    }
}
