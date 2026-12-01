#include "world.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_state.h"
#include "common/entity/npc_type.h"
#include "common/entity/trap_type.h"
#include "common/loader/enemies_config.h"
#include "common/map/layer_type.h"
#include "common/map/tile_info.h"
#include "common/map/tile_type.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "map/tile_position.h"
#include "server/game/entity/animal/animal.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/enemy/enemy.h"
#include "server/game/entity/enemy/enemy_attack.h"
#include "server/game/entity/enemy/target_view.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/entity_id_generator.h"
#include "server/game/entity/npc/npc.h"
#include "server/game/entity/player/player.h"
#include "server/game/entity/position.h"
#include "server/game/entity/projectile/projectile.h"
#include "server/game/entity/rectangle.h"
#include "server/game/game_clock.h"
#include "server/game/map/game_map.h"
#include "server/game/map/zone_location.h"
#include "server/game/random_generator.h"
#include "server/game/world_events.h"

void World::add_npc(EntityID id, std::unique_ptr<Npc>&& npc) {
    entities.emplace(id, std::unique_ptr<Entity>(std::move(npc)));
    dynamic_map.village().add_entity(id, entities.at(id).get());
}

void World::add_npcs() {
    std::vector<Position> positions;
    for (const auto type: {NpcType::CLINT, NpcType::MARNIE, NpcType::PIERRE, NpcType::ROBIN}) {
        const auto position = random_spawn_position(ZoneType::VILLAGE, 0, NPC_WIDTH, NPC_HEIGHT,
                                                    NPC_OFFSET_X, NPC_OFFSET_Y, positions);
        if (!position) {
            throw std::runtime_error("could not find a valid village spawn position for an NPC");
        }
        const auto id = id_generator.next();
        auto npc = std::make_unique<Npc>(ZoneLocation{.zone = ZoneType::VILLAGE, .subzone = 0}, id,
                                         Position(position->get_x(), position->get_y()),
                                         Direction::NONE, EntityState::IDLE, type, generator);
        add_npc(id, std::move(npc));
    }
}

World::World(const GameMap& static_map, RuntimeMap&& runtime_map, const GameClock& clock,
             RandomGenerator& generator, EntityIDGenerator& id_generator,
             const EnemiesConfig* enemies_config, const TrapConfig* traps_config):
        static_map(static_map),
        dynamic_map(std::move(runtime_map)),
        clock(clock),
        generator(generator),
        id_generator(id_generator),
        enemies_config(enemies_config),
        traps_config(traps_config) {
    if (dynamic_map.has_zone(ZoneType::VILLAGE)) {
        add_npcs();
    }
    if (dynamic_map.has_zone(ZoneType::FARM) &&
        (add_animals(AnimalType::COW, INITIAL_FARM_COW_COUNT) != INITIAL_FARM_COW_COUNT ||
         add_animals(AnimalType::CHICKEN, INITIAL_FARM_CHICKEN_COUNT) !=
                 INITIAL_FARM_CHICKEN_COUNT)) {
        throw std::runtime_error("could not find valid farm spawn positions for initial animals");
    }
    world_events.clear();
}

void World::add_enemy(std::unique_ptr<Enemy>&& enemy) {
    const auto id = enemy->get_id();
    const auto location = enemy->get_location();
    entities.emplace(id, std::unique_ptr<Entity>(std::move(enemy)));
    dynamic_map.dungeon(location.subzone).add_entity(id, entities.at(id).get());
    const auto* added = entities.at(id).get();
    world_events.emplace_back(EntitySpawnedEvent{
            .location = location,
            .info = AllEntityInfo(added->get_id(), added->get_kind(), added->get_subtype(),
                                  added->get_position().get_x(), added->get_position().get_y(),
                                  added->get_direction(), added->get_state(), added->flags())});
}

void World::add_trap(SubzoneID room, TrapType type, Position&& position, Direction direction,
                     Rectangle damage_area, uint16_t damage) {
    const auto id = id_generator.next();
    const ZoneLocation location{.zone = ZoneType::DUNGEON, .subzone = room};
    auto trap =
            std::make_unique<Trap>(ZoneLocation{.zone = location.zone, .subzone = location.subzone},
                                   id, std::move(position), direction, EntityState::IDLE, type,
                                   damage, damage_area, generator);
    entities.emplace(id, std::move(trap));
    dynamic_map.dungeon(room).add_entity(id, entities.at(id).get());
    const auto* added = entities.at(id).get();
    world_events.emplace_back(EntitySpawnedEvent{
            .location = location,
            .info = AllEntityInfo(added->get_id(), added->get_kind(), added->get_subtype(),
                                  added->get_position().get_x(), added->get_position().get_y(),
                                  added->get_direction(), added->get_state(), added->flags())});
}

void World::add_animal(AnimalType type, Position&& position) {
    const auto id = id_generator.next();
    auto animal = std::make_unique<Animal>(ZoneLocation{.zone = ZoneType::FARM, .subzone = 0}, id,
                                           std::move(position), Direction::NONE, EntityState::IDLE,
                                           type, generator);
    entities.emplace(id, std::move(animal));
    dynamic_map.farm().add_entity(id, entities.at(id).get());
    const auto* added = entities.at(id).get();
    world_events.emplace_back(EntitySpawnedEvent{
            .location = ZoneLocation{.zone = ZoneType::FARM, .subzone = 0},
            .info = AllEntityInfo(added->get_id(), added->get_kind(), added->get_subtype(),
                                  added->get_position().get_x(), added->get_position().get_y(),
                                  added->get_direction(), added->get_state(), added->flags())});
}

uint8_t World::add_animals(AnimalType type, uint8_t amount) {
    if (!dynamic_map.has_zone(ZoneType::FARM) || amount == 0) {
        return 0;
    }

    const auto limit = type == AnimalType::COW ? MAX_COWS_PER_FARM : MAX_CHICKENS_PER_FARM;
    std::vector<Position> positions;
    uint8_t existing = 0;
    for (const auto& [_, entity]: entities) {
        const auto* animal = dynamic_cast<const Animal*>(entity.get());
        if (animal == nullptr || animal->get_location().zone != ZoneType::FARM) {
            continue;
        }
        if (animal->get_animal_type() == type) {
            ++existing;
        }
        positions.emplace_back(animal->get_position().get_x(), animal->get_position().get_y());
    }

    if (existing >= limit) {
        return 0;
    }
    const auto count = static_cast<uint8_t>(
            std::min<unsigned>(amount, static_cast<unsigned>(limit - existing)));
    uint8_t added = 0;
    while (added < count) {
        const auto position = random_spawn_position(ZoneType::FARM, 0, ANIMAL_WIDTH, ANIMAL_HEIGHT,
                                                    ANIMAL_OFFSET_X, ANIMAL_OFFSET_Y, positions);
        if (!position) {
            break;
        }
        add_animal(type, Position(position->get_x(), position->get_y()));
        positions.emplace_back(position->get_x(), position->get_y());
        ++added;
    }
    return added;
}

bool World::purchase_animals(AnimalType type, uint32_t amount) {
    if (amount == 0 || !dynamic_map.has_zone(ZoneType::FARM) ||
        (type != AnimalType::COW && type != AnimalType::CHICKEN)) {
        return false;
    }

    const uint32_t limit = type == AnimalType::COW ? MAX_COWS_PER_FARM : MAX_CHICKENS_PER_FARM;
    uint32_t existing = 0;
    std::vector<Position> spawn_positions;
    for (const auto& [_, entity]: entities) {
        const auto* animal = dynamic_cast<const Animal*>(entity.get());
        if (animal == nullptr || animal->get_location().zone != ZoneType::FARM) {
            continue;
        }
        if (animal->get_animal_type() == type) {
            ++existing;
        }
        spawn_positions.emplace_back(animal->get_position().get_x(),
                                     animal->get_position().get_y());
    }

    if (existing >= limit || amount > limit - existing) {
        return false;
    }

    std::vector<Position> new_positions;
    new_positions.reserve(amount);
    for (uint32_t i = 0; i < amount; ++i) {
        const auto position =
                random_spawn_position(ZoneType::FARM, 0, ANIMAL_WIDTH, ANIMAL_HEIGHT,
                                      ANIMAL_OFFSET_X, ANIMAL_OFFSET_Y, spawn_positions);
        if (!position) {
            return false;
        }
        new_positions.emplace_back(position->get_x(), position->get_y());
        spawn_positions.emplace_back(position->get_x(), position->get_y());
    }

    for (auto& position: new_positions) {
        add_animal(type, std::move(position));
    }
    return true;
}

std::optional<ProductType> World::animal_product_type(EntityID animal_id) const {
    const auto entity = entities.find(animal_id);
    if (entity == entities.end()) {
        return std::nullopt;
    }
    const auto* animal = dynamic_cast<const Animal*>(entity->second.get());
    if (animal == nullptr || !animal->has_product()) {
        return std::nullopt;
    }
    return animal->get_product_type();
}

bool World::collect_animal_product(EntityID animal_id) {
    const auto entity = entities.find(animal_id);
    if (entity == entities.end()) {
        return false;
    }
    auto* animal = dynamic_cast<Animal*>(entity->second.get());
    return animal != nullptr && animal->collect_product();
}

bool World::has_skull(SubzoneID room) const {
    return std::any_of(entities.begin(), entities.end(), [room](const auto& entry) {
        const auto* enemy = dynamic_cast<const Enemy*>(entry.second.get());
        return enemy != nullptr && enemy->get_location().zone == ZoneType::DUNGEON &&
               enemy->get_location().subzone == room &&
               (enemy->get_enemy_type() == EnemyType::BLUE_SKULL ||
                enemy->get_enemy_type() == EnemyType::GREEN_SKULL);
    });
}

std::optional<Position> World::random_spawn_position(const ZoneType& zone, SubzoneID subzone,
                                                     float width, float height, float offset_x,
                                                     float offset_y,
                                                     const std::vector<Position>& spawn_positions) {
    if (!dynamic_map.has_zone(zone)) {
        return std::nullopt;
    }
    const auto& dimensions = static_map.get_zone(zone).get_dimensions(subzone);
    for (int attempt = 0; attempt < MAX_RANDOM_SPAWN_ATTEMPTS; ++attempt) {
        const auto x =
                static_cast<uint16_t>(generator.get_random_int(0, dimensions.get_width() - 1));
        const auto y =
                static_cast<uint16_t>(generator.get_random_int(0, dimensions.get_height() - 1));
        const TilePosition tile(x, y);
        if (!is_walkable(zone, subzone, tile) || static_map.has_trigger(zone, subzone, tile)) {
            continue;
        }

        const Position position(static_cast<float>(x), static_cast<float>(y));
        const Rectangle hitbox{.width = width,
                               .height = height,
                               .x = position.get_x() + offset_x,
                               .y = position.get_y() + offset_y};
        const auto overlaps_spawn =
                std::any_of(spawn_positions.begin(), spawn_positions.end(),
                            [&hitbox, width, height, offset_x, offset_y](const Position& other) {
                                return hitbox.intersects(Rectangle{.width = width,
                                                                   .height = height,
                                                                   .x = other.get_x() + offset_x,
                                                                   .y = other.get_y() + offset_y});
                            });
        if (overlaps_spawn || !dynamic_map.get_zone(zone)
                                       .get_subzone(subzone)
                                       .get_obstacle_hitboxes(hitbox)
                                       .empty()) {
            continue;
        }
        return position;
    }
    return std::nullopt;
}

bool World::is_placeable(const ZoneType& zone, const SubzoneID& subzone,
                         const TilePosition& position) const {

    const auto& static_zone = static_map.get_zone(zone);

    if (!static_zone.is_in_range(subzone, position.get_x(), position.get_y())) {
        return false;
    }

    const auto tile_gr =
            static_zone.get_tile(subzone, LayerType::LAND, position.get_x(), position.get_y())
                    .get_type();
    const auto tile_str =
            static_zone.get_tile(subzone, LayerType::STRUCTURES, position.get_x(), position.get_y())
                    .get_type();
    const auto tile_obj =
            static_zone.get_tile(subzone, LayerType::EXTRA, position.get_x(), position.get_y())
                    .get_type();

    if (!tile_gr || !tile_str || !tile_obj) {
        return false;
    }

    const auto tile_gr_prop = properties.get_tile_property(*tile_gr);
    // si en la capa ground no es placeable, o que el tipo de tile de estructuras no sea empty
    // o que la capa de estructuras de object no sea empty
    if (!tile_gr_prop.is_placeable || *tile_str != TileType::EMPTY ||
        *tile_obj != TileType::EMPTY) {
        return false;
    }
    return true;
}


/*

    TICK

*/

void World::update(CollisionChecker& collision_checker, const std::vector<Player*>& players) {
    const auto now = clock.minutes_of_day();
    if (now != last_minute_checked) {
        if (dynamic_map.has_zone(ZoneType::FARM)) {
            const auto changed_tiles = dynamic_map.farm().update_plants(now);
            std::transform(
                    changed_tiles.begin(), changed_tiles.end(), std::back_inserter(world_events),
                    [](const TileRuntimeInfo& tile) {
                        return WorldEvent(TileChangedEvent{
                                .location = ZoneLocation{.zone = ZoneType::FARM, .subzone = 0},
                                .tile = tile});
                    });
        }
        last_minute_checked = now;
    }

    for (const auto& [_, entity]: entities) {
        auto* npc = dynamic_cast<Npc*>(entity.get());
        if (npc == nullptr) {
            continue;
        }

        const bool nearby_player =
                std::any_of(players.begin(), players.end(), [npc](const Player* player) {
                    if (!player->connected() ||
                        player->get_actual_location() != npc->get_location()) {
                        return false;
                    }
                    return std::hypot(player->get_position().get_x() - npc->get_position().get_x(),
                                      player->get_position().get_y() -
                                              npc->get_position().get_y()) <= 2.0f;
                });
        npc->set_interaction_paused(nearby_player);
        npc->update(collision_checker);
    }

    std::vector<Trap*> traps;
    for (const auto& [_, entity]: entities) {
        if (auto* trap = dynamic_cast<Trap*>(entity.get())) {
            traps.push_back(trap);
        }
    }

    for (auto* trap: traps) {
        trap->update(collision_checker);
        if (!trap->is_active()) {
            continue;
        }

        for (const auto* player: players) {
            if (!player->connected() || player->is_unconscious() ||
                player->get_actual_location() != trap->get_location() ||
                !trap->get_damage_area().intersects(player->hitbox_at(player->get_position())) ||
                !trap->try_hit(player->get_id())) {
                continue;
            }

            world_events.emplace_back(TrapActivatedEvent{.location = trap->get_location(),
                                                         .player_id = player->get_id(),
                                                         .damage = trap->get_damage()});
        }
    }

    std::vector<Enemy*> enemies;
    for (const auto& [_, entity]: entities) {
        if (auto* enemy = dynamic_cast<Enemy*>(entity.get())) {
            enemies.push_back(enemy);
        }
    }

    for (auto* enemy: enemies) {
        std::vector<TargetView> targets;
        for (auto* player: players) {
            if (player->connected() && !player->is_unconscious() &&
                player->get_actual_location() == enemy->get_location()) {
                targets.push_back(
                        TargetView{.entity = player->get_id(), .position = player->get_position()});
            }
        }
        enemy->decide(targets);
        enemy->update(collision_checker);
    }

    auto distance_between = [](const Entity& first, const Entity& second) {
        return std::hypot(first.get_position().get_x() - second.get_position().get_x(),
                          first.get_position().get_y() - second.get_position().get_y());
    };

    std::map<EntityID, ZoneLocation> currently_gravely_wounded;
    std::set<EntityID> newly_gravely_wounded;
    for (const auto* player: players) {
        const auto& vitals = player->get_vitals();
        if (vitals.get_life() * PERCENTAGE_SCALE <=
            vitals.get_max_life() * PLAYER_SERIOUS_INJURY_HEALTH_PERCENT) {
            const auto location = player->get_actual_location();
            currently_gravely_wounded.emplace(player->get_id(), location);
            const auto previous = gravely_wounded_players.find(player->get_id());
            if (previous == gravely_wounded_players.end() || !(previous->second == location)) {
                newly_gravely_wounded.insert(player->get_id());
            }
        }
    }
    gravely_wounded_players = std::move(currently_gravely_wounded);

    for (auto* enemy: enemies) {
        const auto type = enemy->get_enemy_type();
        if (type != EnemyType::FEMALE_VAMPIRE && type != EnemyType::MALE_VAMPIRE) {
            continue;
        }
        for (auto* partner: enemies) {
            const auto partner_type = partner->get_enemy_type();
            if (partner == enemy || !(partner->get_location() == enemy->get_location()) ||
                !((type == EnemyType::FEMALE_VAMPIRE && partner_type == EnemyType::MALE_VAMPIRE) ||
                  (type == EnemyType::MALE_VAMPIRE && partner_type == EnemyType::FEMALE_VAMPIRE))) {
                continue;
            }
            if (enemy->is_dead()) {
                partner->activate_frenzy();
            }

            const bool nearby_wounded_player = std::any_of(
                    players.begin(), players.end(),
                    [enemy, &distance_between, &newly_gravely_wounded](const Player* player) {
                        return newly_gravely_wounded.contains(player->get_id()) &&
                               player->get_actual_location() == enemy->get_location() &&
                               distance_between(*enemy, *player) <= VAMPIRE_BLOOD_RADIUS;
                    });
            if (nearby_wounded_player) {
                if (!enemy->is_blooded()) {
                    enemy->mark_blooded();
                }
                if (!partner->is_blooded()) {
                    partner->mark_blooded();
                }
            }
        }
    }

    std::vector<EntityID> dead_orcs;
    for (auto* enemy: enemies) {
        if (!enemy->is_dead()) {
            processed_enemy_deaths.erase(enemy->get_id());
        }
        if (enemy->is_dead() && !processed_enemy_deaths.contains(enemy->get_id())) {
            processed_enemy_deaths.insert(enemy->get_id());
            world_events.emplace_back(EnemyKilledEvent{.id = enemy->get_id(),
                                                       .type = enemy->get_enemy_type(),
                                                       .room = enemy->get_location().subzone,
                                                       .group_id = enemy->get_spawn_group_id()});
            const auto drops = enemy->roll_drops(generator);
            for (const auto& drop: drops) {
                if (drop.type != ItemType::ORE) {
                    continue;
                }
                place_ore_drop(enemy->get_location(), static_cast<OreType>(drop.subtype));
            }
        }
        if (enemy->is_dead() && enemy->get_enemy_type() == EnemyType::ORC) {
            dead_orcs.push_back(enemy->get_id());
        }
        if (enemy->is_dead()) {
            continue;
        }

        const auto target_id = enemy->get_target_entity();
        if (!target_id) {
            continue;
        }
        const auto attack = enemy->try_attack();
        if (!attack) {
            continue;
        }

        if (const auto* melee = std::get_if<MeleeAttack>(&*attack)) {
            for (auto* player: players) {
                if (player->get_id() == *target_id &&
                    player->get_actual_location() == enemy->get_location() &&
                    melee->area.intersects(player->hitbox_at(player->get_position()))) {
                    const bool deals_damage =
                            melee->damage > 0 && player->get_vitals().get_life() > 0;
                    player->take_damage(melee->damage);
                    if (deals_damage) {
                        world_events.emplace_back(
                                EnemyDamageEvent{.player_id = player->get_id(),
                                                 .room = enemy->get_location().subzone});
                    }
                }
            }
        } else if (const auto* projectile = std::get_if<ProjectileAttack>(&*attack)) {
            const auto location = enemy->get_location();
            const auto id = id_generator.next();
            auto flame = std::make_unique<Projectile>(
                    ZoneLocation{.zone = location.zone, .subzone = location.subzone}, id,
                    Position(projectile->origin.get_x(), projectile->origin.get_y()),
                    projectile->dir, enemy->get_enemy_type(), projectile->speed,
                    projectile->damage);
            entities.emplace(id, std::move(flame));
            dynamic_map.dungeon(location.subzone).add_entity(id, entities.at(id).get());
            const auto* spawned = entities.at(id).get();
            world_events.emplace_back(EntitySpawnedEvent{
                    .location = location,
                    .info = AllEntityInfo(spawned->get_id(), spawned->get_kind(),
                                          spawned->get_subtype(), spawned->get_position().get_x(),
                                          spawned->get_position().get_y(), spawned->get_direction(),
                                          spawned->get_state(), spawned->flags())});
        }
    }

    std::vector<Projectile*> projectiles;
    for (const auto& [_, entity]: entities) {
        if (auto* projectile = dynamic_cast<Projectile*>(entity.get())) {
            projectiles.push_back(projectile);
        }
    }

    std::vector<EntityID> expired_projectiles;
    for (auto* projectile: projectiles) {
        projectile->update(collision_checker);
        if (!projectile->is_expired()) {
            const auto hit_player = std::find_if(
                    players.begin(), players.end(), [projectile](const Player* player) {
                        return player->connected() && !player->is_unconscious() &&
                               player->get_actual_location() == projectile->get_location() &&
                               projectile->hitbox_at(projectile->get_position())
                                       .intersects(player->hitbox_at(player->get_position()));
                    });
            if (hit_player != players.end()) {
                const bool deals_damage =
                        projectile->get_damage() > 0 && (*hit_player)->get_vitals().get_life() > 0;
                (*hit_player)->take_damage(projectile->get_damage());
                if (deals_damage) {
                    world_events.emplace_back(
                            EnemyDamageEvent{.player_id = (*hit_player)->get_id(),
                                             .room = projectile->get_location().subzone});
                }
                expired_projectiles.push_back(projectile->get_id());
            }
        } else {
            expired_projectiles.push_back(projectile->get_id());
        }
    }

    for (const auto id: expired_projectiles) {
        const auto projectile = entities.find(id);
        if (projectile == entities.end()) {
            continue;
        }
        const auto location = projectile->second->get_location();
        dynamic_map.dungeon(location.subzone).remove_entity(id);
        world_events.emplace_back(EntityRemovedEvent{
                .location = location, .id = id, .reason = EntityRemovedReason::DIED});
        entities.erase(projectile);
    }

    for (const auto id: dead_orcs) {
        const auto orc = entities.find(id);
        if (orc == entities.end()) {
            continue;
        }
        const auto location = orc->second->get_location();
        dynamic_map.dungeon(location.subzone).remove_entity(id);
        world_events.emplace_back(EntityRemovedEvent{
                .location = location, .id = id, .reason = EntityRemovedReason::DIED});
        processed_enemy_deaths.erase(id);
        entities.erase(orc);
    }
}

void World::advance_day() {
    for (const auto& [_, entity]: entities) {
        if (auto* animal = dynamic_cast<Animal*>(entity.get())) {
            animal->advance_day();
        }
    }
    const auto changed_tiles = dynamic_map.advance_day();
    std::transform(changed_tiles.begin(), changed_tiles.end(), std::back_inserter(world_events),
                   [](const auto& changed) {
                       const auto& [zone, subzone_id, tile] = changed;
                       return WorldEvent(TileChangedEvent{
                               .location = ZoneLocation{.zone = zone, .subzone = subzone_id},
                               .tile = tile});
                   });
    last_minute_checked = -1;
}

std::vector<WorldEvent> World::take_events() { return std::exchange(world_events, {}); }

std::vector<TileChangedEvent> World::take_tile_change_events() {
    std::vector<TileChangedEvent> changes;
    for (auto event = world_events.begin(); event != world_events.end();) {
        if (auto* changed = std::get_if<TileChangedEvent>(&*event)) {
            changes.push_back(std::move(*changed));
            event = world_events.erase(event);
        } else {
            ++event;
        }
    }
    return changes;
}

std::vector<TileRuntimeInfo> World::take_tile_changes() {
    std::vector<TileRuntimeInfo> changed_tiles;
    for (auto event = world_events.begin(); event != world_events.end();) {
        if (auto* changed = std::get_if<TileChangedEvent>(&*event)) {
            changed_tiles.push_back(std::move(changed->tile));
            event = world_events.erase(event);
        } else {
            ++event;
        }
    }
    return changed_tiles;
}
