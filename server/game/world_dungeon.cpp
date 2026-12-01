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


bool World::is_valid_dungeon_room(SubzoneID room) const {
    return room != 0 && room <= dungeon_rules.level_count &&
           dynamic_map.has_zone(ZoneType::DUNGEON);
}

void World::spawn_orc_horde(SubzoneID room) {
    if (!is_valid_dungeon_room(room)) {
        return;
    }

    std::vector<Position> spawn_positions;
    for (const auto& [_, entity]: entities) {
        if (entity->get_kind() == EntityKind::ENEMY &&
            entity->get_location() == ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = room}) {
            spawn_positions.push_back(entity->get_position());
        }
    }
    const int count =
            generator.get_random_int(dungeon_rules.orc_group_min, dungeon_rules.orc_group_max);
    const auto group_id = next_enemy_group_id++;
    for (int i = 0; i < count; ++i) {
        spawn_enemy(EnemyType::ORC, room, spawn_positions, group_id);
    }
}

EnemyConfig World::enemy_config(EnemyType type) const {
    if (enemies_config != nullptr) {
        return enemies_config->get_enemy_config(type);
    }

    switch (type) {
        case EnemyType::SKELETON:
            return {.health = DEFAULT_SKELETON_HEALTH, .damage = DEFAULT_SKELETON_DAMAGE};
        case EnemyType::ORC:
            return {.health = DEFAULT_ORC_HEALTH, .damage = DEFAULT_ORC_DAMAGE};
        case EnemyType::FEMALE_VAMPIRE:
            return {.health = DEFAULT_VAMPIRE_FEMALE_HEALTH,
                    .damage = DEFAULT_VAMPIRE_FEMALE_DAMAGE};
        case EnemyType::MALE_VAMPIRE:
            return {.health = DEFAULT_VAMPIRE_MALE_HEALTH, .damage = DEFAULT_VAMPIRE_MALE_DAMAGE};
        case EnemyType::BLUE_SKULL:
            return {.health = NONE_HEALTH, .damage = DEFAULT_BLUE_SKULL_DAMAGE};
        case EnemyType::GREEN_SKULL:
            return {.health = NONE_HEALTH, .damage = DEFAULT_GREEN_SKULL_DAMAGE};
    }
    // tipo desconocido: no debería pasar
    return {.health = NONE_HEALTH, .damage = NONE_DAMAGE};
}

bool World::spawn_enemy(EnemyType type, SubzoneID room, std::vector<Position>& spawn_positions,
                        uint32_t group_id) {
    const auto position =
            random_spawn_position(ZoneType::DUNGEON, room, GROUND_ENEMY_WIDTH, GROUND_ENEMY_HEIGHT,
                                  GROUND_ENEMY_OFFSET_X, GROUND_ENEMY_OFFSET_Y, spawn_positions);
    if (!position) {
        return false;
    }

    auto location = ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = room};
    const auto id = id_generator.next();
    std::unique_ptr<Enemy> enemy;
    if (type == EnemyType::SKELETON) {
        enemy = std::make_unique<Skeleton>(std::move(location), id,
                                           Position(position->get_x(), position->get_y()),
                                           Direction::NONE, EntityState::IDLE, enemy_config(type));
    } else if (type == EnemyType::BLUE_SKULL || type == EnemyType::GREEN_SKULL) {
        enemy = std::make_unique<Skull>(
                std::move(location), id, Position(position->get_x(), position->get_y()),
                Direction::NONE, EntityState::IDLE, enemy_config(type), type);
    } else if (type == EnemyType::ORC) {
        enemy = std::make_unique<Orc>(std::move(location), id,
                                      Position(position->get_x(), position->get_y()),
                                      Direction::NONE, EntityState::IDLE, enemy_config(type));
    } else {
        enemy = std::make_unique<Vampire>(
                std::move(location), id, Position(position->get_x(), position->get_y()),
                Direction::NONE, EntityState::IDLE, enemy_config(type), type);
    }
    enemy->set_spawn_group_id(group_id);
    add_enemy(std::move(enemy));
    spawn_positions.emplace_back(position->get_x(), position->get_y());
    return true;
}

void World::initialize_dungeon_resources(SubzoneID room) {
    if (initialized_dungeon_rooms.contains(room)) {
        return;
    }
    initialized_dungeon_rooms.insert(room);

    auto& dungeon = dynamic_map.dungeon(room);
    std::vector<const TilePosition*> positions;
    for (const auto& [tile, _]: dungeon.get_tiles()) {
        if (is_walkable(ZoneType::DUNGEON, room, *tile) &&
            !static_map.has_trigger(ZoneType::DUNGEON, room, *tile) &&
            !static_map.is_near_to_trigger(ZoneType::DUNGEON, room, *tile)) {
            positions.push_back(tile);
        }
    }
    generator.shuffle(positions);

    // geneerador de ores en la dungeon
    size_t index = 0;
    for (uint8_t count = 0; count < dungeon_rules.ore_nodes_per_level && index < positions.size();
         ++count) {
        const auto& position = *positions[index++];
        const auto ore = dungeon_rules.roll_ore(static_cast<uint8_t>(room), generator);
        if (!dungeon.set_tile_content(position, ore)) {
            continue;
        }
        world_events.emplace_back(TileChangedEvent{
                .location = ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = room},
                .tile = dungeon.get_tile_info(position, clock.minutes_of_day())});
    }

    // generador de cofres abandonados
    for (uint8_t count = 0;
         count < dungeon_rules.abandoned_chests_per_level && index < positions.size(); ++count) {
        const auto& position = *positions[index++];
        // ubicamos siempre que podamos ese cofre en esa posición
        Chest chest;
        const auto gold_amount =
                generator.get_random_int(DUNGEON_CHEST_GOLD_MIN, DUNGEON_CHEST_GOLD_MAX);
        chest.put_inside_item(std::make_unique<Ore>(OreType::GOLD), 0, gold_amount);
        if (!dungeon.set_tile_content(position, std::move(chest))) {
            continue;
        }
        world_events.emplace_back(TileChangedEvent{
                .location = ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = room},
                .tile = dungeon.get_tile_info(position, clock.minutes_of_day())});
    }
}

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
    const auto vampire_type =
            generator.get_random_bool(0.5) ? EnemyType::FEMALE_VAMPIRE : EnemyType::MALE_VAMPIRE;
    spawn_enemy(vampire_type, room, spawn_positions, vampire_group_id);
    // 50/50 independiente de la cantidad de variantes
    const int skull_roll = generator.get_random_int(
            DUNGEON_SKULL_VARIANT_FIRST_INDEX,
            DUNGEON_SKULL_VARIANT_FIRST_INDEX + DUNGEON_SKULL_VARIANT_COUNT - 1);
    const bool is_blue =
            skull_roll < DUNGEON_SKULL_VARIANT_FIRST_INDEX + (DUNGEON_SKULL_VARIANT_COUNT + 1) / 2;
    spawn_enemy(is_blue ? EnemyType::BLUE_SKULL : EnemyType::GREEN_SKULL, room, spawn_positions,
                next_enemy_group_id++);
}

void World::reset_dungeon_room(SubzoneID room) {
    if (room == 0 || room > dungeon_rules.level_count || !dynamic_map.has_zone(ZoneType::DUNGEON)) {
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
    for (const auto id: removed_entities) {
        dynamic_map.dungeon(room).remove_entity(id);
        entities.erase(id);
        processed_enemy_deaths.erase(id);
    }
}

void World::place_ore_drop(const ZoneLocation& location, OreType type) {
    if (location.zone != ZoneType::DUNGEON || !is_valid_dungeon_room(location.subzone)) {
        return;
    }
    auto& dungeon = dynamic_map.dungeon(location.subzone);
    std::vector<const TilePosition*> candidates;
    for (const auto& [tile, _]: dungeon.get_tiles()) {
        if (is_walkable(location.zone, location.subzone, *tile)) {
            candidates.push_back(tile);
        }
    }
    generator.shuffle(candidates);
    for (const auto* tile: candidates) {
        if (!dungeon.set_tile_content(*tile, type)) {
            continue;
        }
        world_events.emplace_back(
                TileChangedEvent{.location = location,
                                 .tile = dungeon.get_tile_info(*tile, clock.minutes_of_day())});
        return;
    }
}

const std::map<EntityID, std::unique_ptr<Entity>>& World::get_entities() const { return entities; }

bool World::damage_enemies(Player& player, const TilePosition& tile, uint16_t damage) {
    const auto player_location = player.get_actual_location();
    const auto target_x = static_cast<float>(tile.get_x()) + TILE_CENTER_OFFSET;
    const auto target_y = static_cast<float>(tile.get_y()) + TILE_CENTER_OFFSET;
    if (std::hypot(player.get_position().get_x() - target_x,
                   player.get_position().get_y() - target_y) > SWORD_ATTACK_RANGE) {
        return false;
    }

    const Rectangle attack_area{.width = TILE_SIZE,
                                .height = TILE_SIZE,
                                .x = static_cast<float>(tile.get_x()),
                                .y = static_cast<float>(tile.get_y())};
    bool hit_enemy = false;
    for (const auto& [_, entity]: entities) {
        auto* enemy = dynamic_cast<Enemy*>(entity.get());
        if (enemy == nullptr || !(enemy->get_location() == player_location) ||
            enemy->is_invulnerable() || enemy->is_dead() ||
            !attack_area.intersects(enemy->hitbox_at(enemy->get_position()))) {
            continue;
        }
        enemy->take_damage(damage);
        hit_enemy = true;
    }
    return hit_enemy;
}

std::pair<ActionResultGame, std::unique_ptr<Ore>> World::extract_ore(const ZoneType& zone,
                                                                     const SubzoneID& subzone,
                                                                     const TilePosition& position) {
    if (zone != ZoneType::DUNGEON) {
        return {ActionResultGame::NOT_ALLOWED_HERE, nullptr};
    }

    const auto ore_type = type_of_ore_at(zone, subzone, position);
    if (!ore_type) {
        return {ActionResultGame::INVALID_TARGET, nullptr};
    }

    auto& dungeon = dynamic_map.dungeon(subzone);
    if (!dungeon.damage_ore(position, dungeon_rules.mining_hits(*ore_type))) {
        return {ActionResultGame::OK, nullptr};
    }

    const bool broken = dungeon_rules.ore_breaks(*ore_type, generator);
    if (!dungeon.remove_tile_content(position)) {
        return {ActionResultGame::INVALID_TARGET, nullptr};
    }

    world_events.emplace_back(
            TileChangedEvent{.location = ZoneLocation{.zone = zone, .subzone = subzone},
                             .tile = dungeon.get_tile_info(position, clock.minutes_of_day())});
    if (broken) {
        return {ActionResultGame::OK, nullptr};
    }

    if (dungeon_rules.silver_attracts_orcs(*ore_type, generator)) {
        spawn_orc_horde(subzone);
    }
    return {ActionResultGame::OK, std::make_unique<Ore>(*ore_type)};
}

std::optional<OreType> World::type_of_ore_at(const ZoneType& zone, const SubzoneID& subzone,
                                             const TilePosition& position) const {
    if (zone != ZoneType::DUNGEON || subzone == 0 || subzone > dungeon_rules.level_count ||
        !is_in_range(zone, position.get_x(), position.get_y())) {
        return std::nullopt;
    }

    const auto tile = dynamic_map.dungeon(subzone).get_tile_info(position, clock.minutes_of_day());
    if (tile.type != ContentType::ORE) {
        return std::nullopt;
    }
    return static_cast<OreType>(tile.sub_type);
}

Chest* World::get_chest(const ZoneLocation& location, const TilePosition& position) {
    if ((location.zone != ZoneType::DUNGEON && location.zone != ZoneType::FARM) ||
        !is_in_range(location.zone, position.get_x(), position.get_y())) {
        return nullptr;
    }
    auto& subzone = location.zone == ZoneType::DUNGEON ? dynamic_map.dungeon(location.subzone) :
                                                         dynamic_map.farm();
    if (!subzone.has_content(position)) {
        return nullptr;
    }
    return subzone.get_chest(position);
}
