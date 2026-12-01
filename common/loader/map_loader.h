#ifndef __MAP_LOADER_H__
#define __MAP_LOADER_H__

#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <utility>

#include "../../server/game/map/game_map.h"
#include "../printer.h"
#include "../tile_codec.h"

#include "json_manager.h"
#include "loader_constants.h"
#include "zone_loader.h"

namespace filesystem = std::filesystem;

class MapLoader {
private:
    JsonManager& manager;
    ZoneLoader zone_loader;
    Printer& printer;

    std::map<ZoneType, Zone> obtain_zones(const json& json);

public:
    explicit MapLoader(JsonManager& manager, Printer& printer, const TileCodec& tile_codec);

    std::optional<GameMap> load_map(const filesystem::path& map_path);

    ~MapLoader() = default;
};

#endif  // __MAP_LOADER_H__
