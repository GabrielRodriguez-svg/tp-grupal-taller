#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/entity/trap_type.h"
#include "common/loader/enemies_config.h"
#include "common/loader/enemy_config.h"
#include "common/map/content_type.h"
#include "common/map/layer_type.h"
#include "common/map/tile_info.h"
#include "common/map/tile_type.h"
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

    for (uint8_t count = 0;
         count < dungeon_rules.abandoned_chests_per_level && index < positions.size(); ++count) {
        const auto& position = *positions[index++];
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

    initialize_dungeon_traps(room);
}

void World::initialize_dungeon_traps(SubzoneID room) {
    constexpr int flamethrower_fire_length = 3;
    constexpr std::array directions{
            std::tuple{0, -1, Direction::UP}, std::tuple{0, 1, Direction::DOWN},
            std::tuple{-1, 0, Direction::LEFT}, std::tuple{1, 0, Direction::RIGHT}};

    const auto& dungeon_map = static_map.get_zone(ZoneType::DUNGEON);
    const auto& dimensions = dungeon_map.get_dimensions(room);
    std::optional<std::pair<uint16_t, uint16_t>> placed_spike;
    const auto valid_floor = [this, room, &dimensions, &placed_spike](int x, int y) {
        if (x < 0 || y < 0 || x >= dimensions.get_width() || y >= dimensions.get_height()) {
            return false;
        }

        const TilePosition position(static_cast<uint16_t>(x), static_cast<uint16_t>(y));
        const bool reserved_for_spikes = placed_spike && placed_spike->first == position.get_x() &&
                                         placed_spike->second == position.get_y();
        return is_walkable(ZoneType::DUNGEON, room, position) &&
               !static_map.has_trigger(ZoneType::DUNGEON, room, position) &&
               !static_map.is_near_to_trigger(ZoneType::DUNGEON, room, position) &&
               !dynamic_map.dungeon(room).has_content(position) && !reserved_for_spikes;
    };

    std::vector<std::pair<uint16_t, uint16_t>> spike_positions;
    for (uint16_t y = 0; y < dimensions.get_height(); ++y) {
        for (uint16_t x = 0; x < dimensions.get_width(); ++x) {
            if (valid_floor(x, y)) {
                spike_positions.emplace_back(x, y);
            }
        }
    }

    if (!spike_positions.empty()) {
        generator.shuffle(spike_positions);
        const auto [x, y] = spike_positions.front();
        const TilePosition position(x, y);
        const auto damage =
                traps_config != nullptr ? traps_config->spikes_damage : DEFAULT_SPIKES_DAMAGE;
        add_trap(room, TrapType::SPIKES,
                 Position(static_cast<float>(position.get_x()),
                          static_cast<float>(position.get_y())),
                 Direction::NONE,
                 Rectangle{.width = 1.0f,
                           .height = 1.0f,
                           .x = static_cast<float>(position.get_x()),
                           .y = static_cast<float>(position.get_y())},
                 damage);
        placed_spike = std::pair{position.get_x(), position.get_y()};
    }

    struct FlamethrowerPlacement {
        uint16_t wall_x;
        uint16_t wall_y;
        Direction direction;
        Rectangle damage_area;
    };
    std::vector<FlamethrowerPlacement> flamethrower_positions;

    for (uint16_t y = 0; y < dimensions.get_height(); ++y) {
        for (uint16_t x = 0; x < dimensions.get_width(); ++x) {
            const auto wall = dungeon_map.get_tile(room, LayerType::STRUCTURES, x, y).get_type();
            if (!wall || (*wall != TileType::WALL && *wall != TileType::INDOOR_WALL)) {
                continue;
            }

            for (const auto& [dx, dy, direction]: directions) {
                bool valid_area = true;
                for (int step = 1; step <= flamethrower_fire_length; ++step) {
                    if (!valid_floor(static_cast<int>(x) + dx * step,
                                     static_cast<int>(y) + dy * step)) {
                        valid_area = false;
                        break;
                    }
                }
                if (!valid_area) {
                    continue;
                }

                const int target_x = static_cast<int>(x) + dx;
                const int target_y = static_cast<int>(y) + dy;
                const float area_x = static_cast<float>(
                        dx < 0 ? static_cast<int>(x) - flamethrower_fire_length : target_x);
                const float area_y = static_cast<float>(
                        dy < 0 ? static_cast<int>(y) - flamethrower_fire_length : target_y);
                flamethrower_positions.push_back(FlamethrowerPlacement{
                        .wall_x = x,
                        .wall_y = y,
                        .direction = direction,
                        .damage_area = Rectangle{
                                .width = dx == 0 ? 1.0f :
                                                   static_cast<float>(flamethrower_fire_length),
                                .height = dy == 0 ? 1.0f :
                                                    static_cast<float>(flamethrower_fire_length),
                                .x = area_x,
                                .y = area_y}});
            }
        }
    }

    if (!flamethrower_positions.empty()) {
        generator.shuffle(flamethrower_positions);
        const auto& placement = flamethrower_positions.front();
        const auto damage = traps_config != nullptr ? traps_config->flamethrower_damage :
                                                      DEFAULT_FLAMETHROWER_DAMAGE;
        add_trap(room, TrapType::FLAMETHROWER,
                 Position(static_cast<float>(placement.wall_x),
                          static_cast<float>(placement.wall_y)),
                 placement.direction, placement.damage_area, damage);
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
    spawn_enemy(
            generator.get_random_bool(0.5) ? EnemyType::FEMALE_VAMPIRE : EnemyType::MALE_VAMPIRE,
            room, spawn_positions, vampire_group_id);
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
        // con un orden de prioridad aleatorio, para que no siempre se pongan en el mismo lugar
        candidates.emplace_back(static_cast<float>(generator.get_random_real(0.0, 1.0)), tile);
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
        !is_in_range(zone, subzone, position.get_x(), position.get_y())) {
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
        !is_in_range(location.zone, location.subzone, position.get_x(), position.get_y())) {
        return nullptr;
    }
    auto& subzone = is_dungeon ? dynamic_map.dungeon(location.subzone) : dynamic_map.farm();
    if (!subzone.has_content(position)) {
        return nullptr;
    }
    return subzone.get_chest(position);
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
            enemy->is_invulnerable() || enemy->is_dead()) {
            continue;
        }

        const auto hitbox = enemy->hitbox_at(enemy->get_position());
        const auto logical_tile = enemy->get_tile_position();
        const TilePosition hitbox_center_tile(
                static_cast<uint16_t>(std::floor(hitbox.x + hitbox.width / 2.0f)),
                static_cast<uint16_t>(std::floor(hitbox.y + hitbox.height / 2.0f)));
        if (!attack_area.intersects(hitbox) && !(tile == logical_tile) &&
            !(tile == hitbox_center_tile)) {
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
