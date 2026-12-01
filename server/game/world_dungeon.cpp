#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/loader/enemies_config.h"
#include "common/loader/enemy_config.h"
#include "common/map/content_type.h"
#include "common/map/tile_info.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/ore_type.h"
#include "map/tile_position.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/enemy/enemy.h"
#include "server/game/entity/enemy/orc.h"
#include "server/game/entity/enemy/skeleton.h"
#include "server/game/entity/enemy/skull.h"
#include "server/game/entity/enemy/vampire.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/entity_id_generator.h"
#include "server/game/entity/player/player.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"
#include "server/game/game_clock.h"
#include "server/game/inventory/chest.h"
#include "server/game/inventory/item/ore/ore.h"
#include "server/game/map/game_map.h"
#include "server/game/map/zone_location.h"
#include "server/game/random_generator.h"
#include "server/game/world_events.h"

#include "action_result_game.h"
#include "world.h"


void World::spawn_dungeon_enemies(SubzoneID room) {
    if (!is_valid_dungeon_room(room) || spawned_dungeon_rooms.contains(room)) {
        return;
    }
    spawned_dungeon_rooms.insert(room);
    initialize_dungeon_resources(room);

    std::vector<Position> spawn_positions;
    spawn_enemy(EnemyType::SKELETON, room, spawn_positions, next_enemy_group_id++);
    const int orc_count =
            generator.get_random_int(dungeon_rules.orc_group_min, dungeon_rules.orc_group_max);
    const auto orc_group_id = next_enemy_group_id++;
    for (int i = 0; i < orc_count; ++i) {
        spawn_enemy(EnemyType::ORC, room, spawn_positions, orc_group_id);
    }
    const auto vampire_group_id = next_enemy_group_id++;
    spawn_enemy(EnemyType::FEMALE_VAMPIRE, room, spawn_positions, vampire_group_id);
    spawn_enemy(EnemyType::MALE_VAMPIRE, room, spawn_positions, vampire_group_id);
    spawn_enemy(generator.get_random_bool(0.5) ? EnemyType::BLUE_SKULL : EnemyType::GREEN_SKULL,
                room, spawn_positions, next_enemy_group_id++);
}

void World::reset_dungeon_room(SubzoneID room) {
    if (!is_valid_dungeon_room(room)) {
        return;
    }
    spawned_dungeon_rooms.erase(room);
    std::vector<EntityID> removed_entities;
    for (const auto& [id, entity]: entities) {
        const auto location = entity->get_location();
        if (location.zone == ZoneType::DUNGEON && location.subzone == room &&
            (entity->get_kind() == EntityKind::ENEMY ||
             entity->get_kind() == EntityKind::PROJECTILE)) {
            removed_entities.push_back(id);
        }
    }
    const auto location = ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = room};
    for (const auto id: removed_entities) {
        dynamic_map.dungeon(room).remove_entity(id);
        world_events.emplace_back(EntityRemovedEvent{
                .location = location, .id = id, .reason = EntityRemovedReason::LEFT_ZONE});
        entities.erase(id);
        processed_enemy_deaths.erase(id);
    }
}

void World::place_ore_drop(const ZoneLocation& location, OreType type) {
    if (location.zone != ZoneType::DUNGEON || !is_valid_dungeon_room(location.subzone)) {
        return;
    }
    auto& dungeon = dynamic_map.dungeon(location.subzone);
    std::vector<std::pair<float, const TilePosition*>> candidates;
    for (const auto& [tile, _]: dungeon.get_tiles()) {
        if (!is_walkable(location.zone, location.subzone, *tile) ||
            static_map.has_trigger(location.zone, location.subzone, *tile) ||
            static_map.is_near_to_trigger(location.zone, location.subzone, *tile)) {
            continue;
        }
    }
    std::sort(candidates.begin(), candidates.end(),
              [](const auto& first, const auto& second) { return first.first < second.first; });
    for (const auto& [_, tile]: candidates) {
        if (!dungeon.set_tile_content(*tile, type)) {
            continue;
        }
        world_events.emplace_back(
                TileChangedEvent{.location = location,
                                 .tile = dungeon.get_tile_info(*tile, clock.minutes_of_day())});
        return;
    }
}

std::optional<OreType> World::type_of_ore_at(const ZoneType& zone, const SubzoneID& subzone,
                                             const TilePosition& position) const {
    if (zone != ZoneType::DUNGEON || !is_valid_dungeon_room(subzone) ||
        !is_in_range(zone, position.get_x(), position.get_y())) {
        return std::nullopt;
    }

    const auto& dungeon = dynamic_map.dungeon(subzone);
    if (!dungeon.has_content(position)) {
        return std::nullopt;
    }
    const auto tile = dungeon.get_tile_info(position, clock.minutes_of_day());
    if (tile.type != ContentType::ORE) {
        return std::nullopt;
    }
    return static_cast<OreType>(tile.sub_type);
}

Chest* World::get_chest(const ZoneLocation& location, const TilePosition& position) {
    const bool is_dungeon = location.zone == ZoneType::DUNGEON;
    if ((!is_dungeon && location.zone != ZoneType::FARM) || !dynamic_map.has_zone(location.zone) ||
        (is_dungeon && !is_valid_dungeon_room(location.subzone)) ||
        !is_in_range(location.zone, position.get_x(), position.get_y())) {
        return nullptr;
    }
    auto& subzone = is_dungeon ? dynamic_map.dungeon(location.subzone) : dynamic_map.farm();
    if (!subzone.has_content(position)) {
        return nullptr;
    }
    return subzone.get_chest(position);
}
