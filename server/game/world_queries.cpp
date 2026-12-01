#include <algorithm>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <vector>

#include "common/constants.h"
#include "common/loader/trigger_target.h"
#include "common/map/layer_info.h"
#include "common/map/layer_type.h"
#include "common/map/tile_info.h"
#include "common/map/tile_type.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/game_operations.h"
#include "map/entity_obstacle.h"
#include "map/tile_position.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/rectangle.h"
#include "server/game/game_clock.h"
#include "server/game/map/dimension.h"
#include "server/game/map/game_map.h"

#include "world.h"

std::vector<LayerInfo> World::get_static_zone(const ZoneType& zone) const {
    return get_static_zone(zone, 0);
}

std::vector<LayerInfo> World::get_static_zone(const ZoneType& zone,
                                              const SubzoneID& subzone) const {
    return static_map.get_layers_info(zone, subzone);
}

std::vector<ServerOp::ZoneMap> World::get_world_map() const {
    std::vector<ServerOp::ZoneMap> zones;
    const auto& all_zones = static_map.get_all_zones();
    zones.reserve(all_zones.size());

    std::transform(all_zones.begin(), all_zones.end(), std::back_inserter(zones),
                   [this](const auto* zone) {
                       const auto& dimensions = zone->get_dimensions();
                       const auto& all_subzones = zone->get_all_subzones();

                       std::vector<ServerOp::SubzoneMap> subzones;
                       subzones.reserve(all_subzones.size());

                       std::transform(all_subzones.begin(), all_subzones.end(),
                                      std::back_inserter(subzones),
                                      [zone, this](const auto* subzone) {
                                          return ServerOp::SubzoneMap(
                                                  subzone->get_id(),
                                                  static_map.get_layers_info(zone->get_type(),
                                                                             subzone->get_id()));
                                      });

                       return ServerOp::ZoneMap(zone->get_type(), dimensions.get_width(),
                                                dimensions.get_height(), std::move(subzones));
                   });

    return zones;
}

std::vector<TileRuntimeInfo> World::get_runtime_zone(const ZoneType& zone) const {
    return get_runtime_zone(zone, 0);
}

std::vector<TileRuntimeInfo> World::get_runtime_zone(const ZoneType& zone,
                                                     const SubzoneID& subzone) const {
    switch (zone) {

        case (ZoneType::FARM): {
            return dynamic_map.farm().get_tiles_info(clock.minutes_of_day());
        }
        case (ZoneType::HOUSE): {
            return dynamic_map.house().get_tiles_info(clock.minutes_of_day());
        }
        case (ZoneType::COMUNITY_CENTER): {
            return dynamic_map.community_center().get_tiles_info(clock.minutes_of_day());
        }
        case (ZoneType::VILLAGE): {
            return dynamic_map.village().get_tiles_info(clock.minutes_of_day());
        }
        case (ZoneType::DUNGEON): {
            return (subzone > 0 && subzone <= dungeon_rules.level_count) ?
                           dynamic_map.dungeon(subzone).get_tiles_info(clock.minutes_of_day()) :
                           std::vector<TileRuntimeInfo>{};
        }
        default: {
            // empty
            return std::vector<TileRuntimeInfo>{};
        }
    }
}

const Dimension& World::get_zone_dimensions(const ZoneType& zone) const {
    return static_map.get_zone(zone).get_dimensions();
}

bool World::is_bed_tile(const ZoneLocation& location, const TilePosition& position) const {
    if (location.zone != ZoneType::HOUSE) {
        return false;
    }

    const auto zones = static_map.get_all_zones();
    const auto house = std::find_if(zones.begin(), zones.end(), [](const Zone* zone) {
        return zone->get_type() == ZoneType::HOUSE;
    });
    if (house == zones.end() || !(*house)->is_in_range(position.get_x(), position.get_y())) {
        return false;
    }

    try {
        return (*house)->get_tile(location.subzone, LayerType::OBJECTS, position.get_x(),
                                  position.get_y())
                       .get_type() == TileType::BED;
    } catch (const std::out_of_range&) {
        return false;
    }
}

std::vector<TilePosition> World::get_bed_tiles() const {
    std::vector<TilePosition> beds;
    const auto zones = static_map.get_all_zones();
    const auto house = std::find_if(zones.begin(), zones.end(), [](const Zone* zone) {
        return zone->get_type() == ZoneType::HOUSE;
    });
    if (house == zones.end()) {
        return beds;
    }

    const auto& dimensions = (*house)->get_dimensions();
    for (uint16_t y = 0; y < dimensions.get_height(); ++y) {
        for (uint16_t x = 0; x < dimensions.get_width(); ++x) {
            try {
                if ((*house)->get_tile(0, LayerType::OBJECTS, x, y).get_type() == TileType::BED) {
                    beds.emplace_back(x, y);
                }
            } catch (const std::out_of_range&) {
                return beds;
            }
        }
    }
    return beds;
}


/*

    CONSULTAS PARA MOVIMIENTO Y COLISIONES

*/

bool World::is_walkable(const ZoneType& zone, const SubzoneID& subzone,
                        const TilePosition& position) const {
    if (!dynamic_map.has_zone(zone)) {
        return false;
    }
    auto& static_zone = static_map.get_zone(zone);
    if (!static_zone.is_in_range(position.get_x(), position.get_y())) {
        return false;
    }
    auto& tile_gr =
            static_zone.get_tile(subzone, LayerType::GROUND, position.get_x(), position.get_y());
    auto& tile_str = static_zone.get_tile(subzone, LayerType::STRUCTURES, position.get_x(),
                                          position.get_y());
    auto& tile_obj =
            static_zone.get_tile(subzone, LayerType::OBJECTS, position.get_x(), position.get_y());

    const auto& prop_gr = properties.get_tile_property(tile_gr.get_type());
    const auto& prop_str = properties.get_tile_property(tile_str.get_type());
    const auto& prop_obj = properties.get_tile_property(tile_obj.get_type());

    if (tile_gr.get_type() == TileType::WATER && tile_str.get_type() == TileType::BRIDGE) {
        return true;
    }

    if (prop_gr.is_solid || prop_str.is_solid || prop_obj.is_solid) {
        return false;
    }

    const auto& runtime_subzone = dynamic_map.get_zone(zone).get_subzone(subzone);
    if (runtime_subzone.has_content(position) && !runtime_subzone.has_plant(position)) {
        return false;
    }

    return true;
}


bool World::is_in_range(const ZoneType& zone, const uint16_t x_tile_pos,
                        const uint16_t y_tile_pos) const {
    return static_map.get_zone(zone).is_in_range(x_tile_pos, y_tile_pos);
}


bool World::is_tile_blocking(const ZoneType& zone, const SubzoneID& subzone,
                             const uint16_t x_tile_pos, const uint16_t y_tile_pos) const {
    return !is_walkable(zone, subzone, TilePosition(x_tile_pos, y_tile_pos));
}

std::vector<EntityObstacle> World::get_obstacle_hitboxes(const ZoneType& zone,
                                                         const SubzoneID& subzone,
                                                         const Rectangle& area,
                                                         EntityID ignore_entity) const {
    if (!dynamic_map.has_zone(zone)) {
        return {};
    }
    return dynamic_map.get_zone(zone).get_subzone(subzone).get_obstacle_hitboxes(area,
                                                                                 ignore_entity);
}

bool World::has_trigger(const ZoneType& zone, const SubzoneID& subzone, const uint16_t x_tile_pos,
                        const uint16_t y_tile_pos) const {
    return static_map.get_zone(zone).is_in_range(x_tile_pos, y_tile_pos) &&
           static_map.has_trigger(zone, subzone, TilePosition(x_tile_pos, y_tile_pos));
}

const TriggerTarget& World::get_trigger_target(const ZoneType& zone, const SubzoneID& subzone,
                                               const uint16_t x_tile_pos,
                                               const uint16_t y_tile_pos) const {
    return static_map.get_trigger_target(zone, subzone, TilePosition(x_tile_pos, y_tile_pos));
}
