#include "map_loader.h"

#include <cstdint>
#include <exception>
#include <filesystem>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "common/loader/json_manager.h"
#include "common/map/zone_type.h"
#include "common/printer.h"
#include "server/game/map/game_map.h"
#include "server/game/map/zone.h"

#include "loader_constants.h"

MapLoader::MapLoader(JsonManager& manager, Printer& printer, const TileCodec& tile_codec):
        manager(manager), zone_loader(manager, printer, tile_codec), printer(printer) {}

std::optional<GameMap> MapLoader::load_map(const filesystem::path& map_path) {
    try {
        const auto json_map = manager.load_json_from_path(map_path);
        if (!json_map.is_object()) {
            throw std::runtime_error("el JSON del mapa debe ser un objeto");
        }
        if (!json_map.contains(id_json_key) || !json_map.at(id_json_key).is_number_integer()) {
            throw std::runtime_error("el mapa debe tener un id entero");
        }
        const auto& id_json = json_map.at(id_json_key);
        uint64_t id_value = 0;
        if (id_json.is_number_unsigned()) {
            id_value = id_json.get<uint64_t>();
        } else {
            const auto signed_id = id_json.get<int64_t>();
            if (signed_id < 0) {
                throw std::runtime_error("id de mapa fuera del rango permitido");
            }
            id_value = static_cast<uint64_t>(signed_id);
        }
        if (id_value > std::numeric_limits<MapID>::max()) {
            throw std::runtime_error("id de mapa fuera del rango permitido");
        }
        if (!json_map.contains(name_json_key) || !json_map.at(name_json_key).is_string()) {
            throw std::runtime_error("el mapa debe tener un name string");
        }
        if (!json_map.contains(zones_json_key) || !json_map.at(zones_json_key).is_array() ||
            json_map.at(zones_json_key).empty()) {
            throw std::runtime_error("el mapa debe tener un array zones no vacio");
        }

        const auto id = static_cast<MapID>(id_value);
        std::string name = json_map.at(name_json_key).get<std::string>();
        std::map<ZoneType, Zone> map_zones{};

        for (size_t index = 0; index < json_map.at(zones_json_key).size(); ++index) {
            const auto& zone_json = json_map.at(zones_json_key).at(index);
            if (!zone_json.is_object() || !zone_json.contains(file_json_key) ||
                !zone_json.at(file_json_key).is_string()) {
                throw std::runtime_error("entrada zones[" + std::to_string(index) +
                                         "] debe contener file como string");
            }
            const auto zone_path_cast = zone_json.at(file_json_key).get<std::string>();
            if (zone_path_cast.empty()) {
                throw std::runtime_error("entrada zones[" + std::to_string(index) +
                                         "] tiene file vacio");
            }
            filesystem::path path_to_actual_zone = map_path.parent_path() / zone_path_cast;

            if (!filesystem::exists(path_to_actual_zone) ||
                !filesystem::is_regular_file(path_to_actual_zone)) {
                printer.stderr("Mapa " + map_path.string() + ", zona " + zone_path_cast +
                               ": ruta inexistente o no es un archivo");
                return std::nullopt;
            }

            auto&& root_zone = zone_loader.load_zone_from_path(path_to_actual_zone);
            if (root_zone.has_value()) {
                const auto& res_pair = map_zones.emplace(root_zone.value().get_type(),
                                                         std::move(root_zone.value()));
                if (!res_pair.second) {
                    printer.stderr("Zone " + zone_path_cast +
                                   " duplicated at map: " + map_path.string());
                    return std::nullopt;
                }
            } else {
                printer.stderr("Failed to load zone with path: " + zone_path_cast +
                               " at map: " + map_path.string());
                return std::nullopt;
            }
        }
        return GameMap(id, name, std::move(map_zones));

    } catch (const std::exception& e) {  // includes FileError & JsonError
        printer.stderr("Error al cargar mapa " + map_path.string() + ": " + e.what());
        return std::nullopt;
    } catch (...) {
        printer.stderr("Error desconocido al cargar mapa " + map_path.string());
        return std::nullopt;
    }
}
