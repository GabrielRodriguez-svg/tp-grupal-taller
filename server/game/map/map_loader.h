#ifndef __MAP_LOADER_H__
#define __MAP_LOADER_H__

#include <fstream>
#include <string>

#include <nlohmann/json.hpp>

#include "game_map.h"
#include "json_manager.h"

using json = nlohmann::json;

class MapLoader {
private:
    JsonManager& manager;

    std::string get_layer_path(const json& map_json, const std::string& layer_id);

public:
    explicit MapLoader(JsonManager& manager);

    GameMap load_map(const std::string& map_path);

    ~MapLoader();
};

#endif  // __MAP_LOADER_H__
