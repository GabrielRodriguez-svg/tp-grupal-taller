#ifndef __ZONE_LOADER_H__
#define __ZONE_LOADER_H__

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../server/game/map/zone.h"
#include "../printer.h"

#include "json_manager.h"
#include "loader_constants.h"

namespace filesystem = std::filesystem;

class ZoneLoader {

private:
    JsonManager& manager;
    Printer& printer;

    std::optional<SubZone> obtain_subzone(const json& json, const ZoneType& type);

    std::vector<Tile> obtain_tiles(const json& json);

    std::optional<std::map<LayerType, Layer>> obtain_layers(const json& json,
                                                            const SubzoneID& id_sbz,
                                                            const ZoneType& type);

public:
    explicit ZoneLoader(JsonManager& manager, Printer& printer);

    std::optional<Zone> load_zone_from_path(const filesystem::path& zone_path);
};


#endif  // __ZONE_LOADER_H__
