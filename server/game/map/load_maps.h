#ifndef __LOAD_MAPS_H__
#define __LOAD_MAPS_H__

#include <filesystem>
#include <utility>
#include <vector>

#include "../../../common/loader/map_loader.h"
#include "error/directory_error.h"
#include "error/empty_error.h"
#include "error/non_exist_config_error.h"
#include "error/non_exist_error.h"

#include "game_map.h"

namespace fileManager = std::filesystem;

class MapsLoader {
private:
    fileManager::path map_directory;
    MapLoader& map_loader;

public:
    explicit MapsLoader(const fileManager::path& map_directory, MapLoader& map_loader);

    std::vector<GameMap> load();
};

#endif  // __LOAD_MAPS_H__
