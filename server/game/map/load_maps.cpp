#include "load_maps.h"

#include <filesystem>
#include <string_view>
#include <utility>
#include <vector>

#include "common/loader/map_loader.h"
#include "server/game/map/game_map.h"

constexpr std::string_view MAP_CONFIG = "map.json";

MapsLoader::MapsLoader(const fileManager::path& map_directory, MapLoader& map_loader):
        map_directory(map_directory), map_loader(map_loader) {
    if (not fileManager::exists(map_directory)) {
        throw NonExistError();
    }
    if (not fileManager::is_directory(map_directory)) {
        throw DirectoryError();
    }
}

std::vector<GameMap> MapsLoader::load() {
    std::vector<GameMap> available_maps{};

    for (const auto& map_entry: fileManager::directory_iterator(map_directory)) {
        if (filesystem::is_directory(map_entry)) {  // si la enty es un directorio (/map1)
            filesystem::path path_to_config = map_entry.path() / MAP_CONFIG;  // maps/map1/map.json
            if (!filesystem::exists(path_to_config) ||
                !filesystem::is_regular_file(path_to_config)) {
                // que exista el mapa pero no su configuracion es un error
                throw NonExistConfig();
            }
            auto&& map_obtained = map_loader.load_map(path_to_config);
            if (map_obtained.has_value()) {
                available_maps.push_back(std::move(map_obtained.value()));
            }
        }
    }

    // Si no hay mapas en el servidor, no se puede jugar; es un error serio
    if (available_maps.empty()) {
        throw EmptyError();
    }

    return available_maps;
}
