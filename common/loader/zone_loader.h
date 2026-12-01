#ifndef __ZONE_LOADER_H__
#define __ZONE_LOADER_H__

#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../server/game/map/properties.h"
#include "../../server/game/map/runtime/runtime_subzone.h"
#include "../../server/game/map/zone.h"
#include "../map/prefab_placement.h"
#include "../printer.h"
#include "../tile_codec.h"

#include "json_manager.h"
#include "loader_constants.h"
#include "trigger_target.h"

namespace filesystem = std::filesystem;

class ZoneLoader {

private:
    JsonManager& manager;
    Printer& printer;
    const TileCodec& tile_codec;

    std::optional<SubZone> obtain_subzone(const json& j, const ZoneType& type, uint32_t width,
                                          uint32_t height, uint32_t format_version);

    std::vector<Tile> obtain_tiles(const json& tiles_json, uint32_t width, uint32_t height,
                                   SubzoneID subzone, size_t layer, uint32_t format_version);

    std::vector<uint8_t> obtain_collision(const json& subzone_json, uint32_t width, uint32_t height,
                                          SubzoneID subzone);

    std::vector<PrefabPlacement> obtain_prefab_placements(const json& subzone_json, uint32_t width,
                                                          uint32_t height, SubzoneID subzone,
                                                          size_t layer_count);

    std::map<TilePosition, TriggerTarget> obtain_triggers(const json& j, uint32_t width,
                                                          uint32_t height, SubzoneID subzone);

    std::optional<std::map<LayerType, Layer>> obtain_layers(const json& j, const SubzoneID& id_sbz,
                                                            const ZoneType& type, uint32_t width,
                                                            uint32_t height,
                                                            uint32_t format_version);


public:
    explicit ZoneLoader(JsonManager& manager, Printer& printer, const TileCodec& tile_codec);

    std::optional<Zone> load_zone_from_path(const filesystem::path& zone_path);
};


#endif  // __ZONE_LOADER_H__
