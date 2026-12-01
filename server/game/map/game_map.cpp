#include "game_map.h"

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/loader/trigger_target.h"
#include "common/map/layer_info.h"
#include "common/map/zone_type.h"
#include "server/game/map/tile_position.h"
#include "server/game/map/zone.h"

#include "zone_manager.h"

GameMap::GameMap(const uint16_t id, const std::string& name, std::map<ZoneType, Zone>&& zones):
        id(id), name(name), manager(std::move(zones)) {}

const std::string& GameMap::get_name() const { return name; }

const MapID& GameMap::get_id() const { return id; }

const Zone& GameMap::get_zone(const ZoneType& zone_type) const {
    return manager.get_zone(zone_type);
}

std::vector<LayerInfo> GameMap::get_layers_info(const ZoneType& zone) const {
    return get_layers_info(zone, 0);
}

std::vector<const Zone*> GameMap::get_all_zones() const { return manager.get_zones(); }

std::vector<LayerInfo> GameMap::get_layers_info(const ZoneType& zone,
                                                const SubzoneID& subzone) const {
    auto& zone_ = manager.get_zone(zone);
    return zone_.get_all_tiles(subzone);
}

const TriggerTarget& GameMap::get_trigger_target(const ZoneType& zone, const SubzoneID& subzone,
                                                 const TilePosition& position) const {
    return manager.get_zone(zone).get_subzone(subzone).get_target(position);
}

bool GameMap::has_trigger(const ZoneType& zone, const SubzoneID& subzone,
                          const TilePosition& position) const {
    return manager.get_zone(zone).get_subzone(subzone).has_trigger(position);
}

bool GameMap::is_near_to_trigger(const ZoneType& zone, const SubzoneID& subzone,
                                 const TilePosition& position) const {
    const auto& zone_ = manager.get_zone(zone);
    return manager.get_zone(zone).get_subzone(subzone).is_near_to_trigger(
            position, zone_.get_dimensions(subzone).get_width(),
            zone_.get_dimensions(subzone).get_height());
}
