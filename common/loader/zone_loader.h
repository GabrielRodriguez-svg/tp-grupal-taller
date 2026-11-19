#ifndef __ZONE_LOADER_H__
#define __ZONE_LOADER_H__

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../server/game/map/properties.h"
#include "../../server/game/map/runtime/runtime_subzone.h"
#include "../../server/game/map/zone.h"
#include "../printer.h"

#include "json_manager.h"
#include "loader_constants.h"
#include "trigger_target.h"

namespace filesystem = std::filesystem;

class ZoneLoader {

private:
    JsonManager& manager;
    Printer& printer;

    std::optional<SubZone> obtain_subzone(const json& j, const ZoneType& type);

    std::vector<Tile> obtain_tiles(const json& j);

    std::map<TilePosition, TriggerTarget> obtain_triggers(const json& j);

    std::optional<std::map<LayerType, Layer>> obtain_layers(const json& j, const SubzoneID& id_sbz,
                                                            const ZoneType& type);


public:
    explicit ZoneLoader(JsonManager& manager, Printer& printer);

    std::optional<Zone> load_zone_from_path(const filesystem::path& zone_path);
};


#endif  // __ZONE_LOADER_H__
