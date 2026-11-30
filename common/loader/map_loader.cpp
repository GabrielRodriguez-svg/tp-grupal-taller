#include "map_loader.h"

#include <cstdint>
#include <exception>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>

#include "common/loader/json_manager.h"
#include "common/map/zone_type.h"
#include "common/printer.h"
#include "server/game/map/game_map.h"
#include "server/game/map/zone.h"

#include "loader_constants.h"

MapLoader::MapLoader(JsonManager& manager, Printer& printer):
        manager(manager), zone_loader(manager, printer), printer(printer) {}

std::optional<GameMap> MapLoader::load_map(const filesystem::path& map_path) {
    try {
        const auto json_map = manager.load_json_from_path(map_path);

        uint16_t id = static_cast<uint16_t>(json_map.at(id_json_key));
        std::string name = static_cast<std::string>(json_map.at(name_json_key));
        std::map<ZoneType, Zone> map_zones{};

        for (const auto& zone_json: json_map.at(zones_json_key)) {
            const auto& zone_path = static_cast<std::string>(zone_json.at(file_json_key));
            const auto zone_path_cast = static_cast<std::string>(zone_path);
            filesystem::path path_to_actual_zone = map_path.parent_path() / zone_path_cast;

            if (!filesystem::exists(path_to_actual_zone) ||
                !filesystem::is_regular_file(path_to_actual_zone)) {
                printer.stderr("Path: " + path_to_actual_zone.string() +
                               "does not exist or is an invalid file");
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
                               "at map: " + map_path.string());
                return std::nullopt;
            }
        }
        return GameMap(id, name, std::move(map_zones));

    } catch (const std::exception& e) {  // includes FileError & JsonError
        printer.stderr(e.what());
        return std::nullopt;
    } catch (...) {
        printer.stderr("an unknown error has occurred!");
        return std::nullopt;
    }
}
