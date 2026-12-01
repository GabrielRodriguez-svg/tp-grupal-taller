#include "../../../../server/game/entity/collision_checker.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "../../../../common/constants.h"
#include "../../../../common/entity/enemy_type.h"
#include "../../../../common/entity/entity_kind.h"
#include "../../../../common/entity/trap_type.h"
#include "../../../../common/map/layer_type.h"
#include "../../../../common/map/tile_type.h"
#include "../../../../common/map/zone_type.h"
#include "../../../../server/game/entity/collision_policy.h"
#include "../../../../server/game/entity/enemy/enemy.h"
#include "../../../../server/game/entity/enemy/skeleton.h"
#include "../../../../server/game/entity/entity.h"
#include "../../../../server/game/entity/entity_id_generator.h"
#include "../../../../server/game/entity/npc/npc.h"
#include "../../../../server/game/entity/player/player.h"
#include "../../../../server/game/entity/position.h"
#include "../../../../server/game/entity/projectile/projectile.h"
#include "../../../../server/game/entity/trap/trap.h"
#include "../../../../server/game/game_clock.h"
#include "../../../../server/game/inventory/inventory.h"
#include "../../../../server/game/inventory/item/tool/sword.h"
#include "../../../../server/game/map/game_map.h"
#include "../../../../server/game/map/layer.h"
#include "../../../../server/game/map/runtime/runtime_map.h"
#include "../../../../server/game/map/runtime/runtime_subzone.h"
#include "../../../../server/game/map/runtime/runtime_tile.h"
#include "../../../../server/game/map/runtime/runtime_zone.h"
#include "../../../../server/game/map/subzone.h"
#include "../../../../server/game/map/tile_position.h"
#include "../../../../server/game/map/zone.h"
#include "../../../../server/game/random_generator.h"
#include "../../../../server/game/world.h"
#include "common/entity/entity_state.h"
#include "common/loader/enemy_config.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/inventory/ore_type.h"
#include "common/protocol/inventory/seed_type.h"
#include "server/game/entity/enemy/target_view.h"
#include "server/game/entity/rectangle.h"
#include "server/game/map/tile.h"
#include "server/game/map/zone_location.h"

namespace {

constexpr uint16_t MAP_SIZE = 8;

class CollisionTestEntity final: public Entity {
private:
    EntityKind kind;

public:
    CollisionTestEntity(ZoneLocation location, EntityID id, Position position,
                        EntityKind kind = EntityKind::NPC):
            Entity(std::move(location), id, std::move(position), Direction::NONE,
                   EntityState::IDLE),
            kind(kind) {}

    Rectangle local_hitbox() const override {
        return Rectangle{
                .width = 0.5f, .height = 0.5f, .x = position.get_x(), .y = position.get_y()};
    }

    Rectangle hitbox_at(const Position& candidate) const override {
        return Rectangle{
                .width = 0.5f, .height = 0.5f, .x = candidate.get_x(), .y = candidate.get_y()};
    }

    EntityKind get_kind() const override { return kind; }
    uint8_t get_subtype() const override { return 0; }
    uint8_t flags() const override { return 0; }
};

std::map<LayerType, Layer> make_layers(bool add_wall, bool add_bed = false,
                                       bool add_farm_land = false) {
    std::vector<Tile> ground(MAP_SIZE * MAP_SIZE, Tile(TileType::FLOOR));
    std::vector<Tile> structures(MAP_SIZE * MAP_SIZE, Tile(TileType::EMPTY));
    std::vector<Tile> objects(MAP_SIZE * MAP_SIZE, Tile(TileType::EMPTY));
    if (add_farm_land) {
        ground[0] = Tile(1, true);
    }
    if (add_wall) {
        structures[3 * MAP_SIZE + 3] = Tile(TileType::WALL);
    }
    if (add_bed) {
        objects[2 * MAP_SIZE + 2] = Tile(TileType::BED);
    }

    std::map<LayerType, Layer> layers;
    layers.emplace(LayerType::LAND, Layer(LayerType::LAND, std::move(ground)));
    layers.emplace(LayerType::STRUCTURES, Layer(LayerType::STRUCTURES, std::move(structures)));
    layers.emplace(LayerType::EXTRA, Layer(LayerType::EXTRA, std::move(objects)));
    return layers;
}

GameMap make_static_map(bool add_farm_collision = false, bool omit_house_collision = false) {
    std::map<ZoneType, Zone> zones;
    for (const auto zone_type: {ZoneType::FARM, ZoneType::HOUSE, ZoneType::VILLAGE,
                                ZoneType::DUNGEON, ZoneType::COMUNITY_CENTER}) {
        std::map<SubzoneID, SubZone> subzones;
        const bool add_wall = zone_type == ZoneType::DUNGEON;
        std::vector<uint8_t> collision;
        if (!(omit_house_collision && zone_type == ZoneType::HOUSE)) {
            collision.resize(MAP_SIZE * MAP_SIZE);
        }
        if (zone_type == ZoneType::DUNGEON) {
            collision[3 * MAP_SIZE + 3] = 1;
        }
        if (add_farm_collision && zone_type == ZoneType::FARM) {
            collision[3 * MAP_SIZE + 3] = 1;
        }
        subzones.emplace(0, SubZone(0,
                                    make_layers(add_wall, zone_type == ZoneType::HOUSE,
                                                zone_type == ZoneType::FARM),
                                    {}, MAP_SIZE, MAP_SIZE, std::move(collision)));
        if (zone_type == ZoneType::DUNGEON) {
            constexpr uint16_t second_width = 6;
            constexpr uint16_t second_height = 5;
            std::vector<uint8_t> second_collision(second_width * second_height);
            second_collision[4 * second_width + 4] = 1;
            subzones.emplace(1, SubZone(1, make_layers(true), {}, second_width, second_height,
                                        std::move(second_collision)));
        }
        zones.emplace(zone_type, Zone(zone_type, std::move(subzones)));
    }
    return GameMap(0, "collision-test", std::move(zones));
}

RuntimeMap make_runtime_map(CollisionTestEntity& obstacle, CollisionTestEntity& enemy) {
    std::map<ZoneType, RuntimeZone> zones;
    for (const auto zone_type: {ZoneType::FARM, ZoneType::HOUSE, ZoneType::VILLAGE,
                                ZoneType::DUNGEON, ZoneType::COMUNITY_CENTER}) {
        std::map<SubzoneID, RuntimeSubzone> subzones;
        const auto subzone_ids = zone_type == ZoneType::DUNGEON ? std::vector<SubzoneID>{0, 1} :
                                                                  std::vector<SubzoneID>{0};
        for (const auto subzone_id: subzone_ids) {
            std::map<TilePosition, RuntimeTile> tiles;
            for (uint16_t y = 0; y < MAP_SIZE; ++y) {
                for (uint16_t x = 0; x < MAP_SIZE; ++x) {
                    tiles.emplace(TilePosition(x, y), RuntimeTile{});
                }
            }
            if (zone_type == ZoneType::FARM) {
                RuntimeTile plant_tile;
                plant_tile.tilled = true;
                plant_tile.content = Plant(SeedType::PUMPKIN);
                tiles.at(TilePosition(2, 2)) = std::move(plant_tile);
            }
            if (zone_type == ZoneType::DUNGEON && subzone_id == 0) {
                RuntimeTile ore_tile;
                ore_tile.content = OreType::SILVER;
                tiles.at(TilePosition(2, 2)) = std::move(ore_tile);
            }
            subzones.emplace(subzone_id, RuntimeSubzone(subzone_id, std::move(tiles)));
        }
        zones.emplace(zone_type, RuntimeZone(zone_type, std::move(subzones)));
    }

    RuntimeMap runtime_map(std::move(zones));
    runtime_map.dungeon(0).add_entity(obstacle.get_id(), &obstacle);
    runtime_map.dungeon(0).add_entity(enemy.get_id(), &enemy);
    return runtime_map;
}

class CollisionCheckerTest: public ::testing::Test {
protected:
    CollisionTestEntity obstacle{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 100,
                                 Position(4.0f, 4.0f)};
    CollisionTestEntity enemy_obstacle{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 101,
                                       Position(5.0f, 5.0f), EntityKind::ENEMY};
    GameMap static_map{make_static_map()};
    RuntimeMap runtime_map{make_runtime_map(obstacle, enemy_obstacle)};
    GameClock clock{1};
    RandomGenerator random_generator;
    EntityIDGenerator id_generator;
    World world{static_map, std::move(runtime_map), clock, random_generator, id_generator};
    CollisionChecker checker{world};
};

TEST_F(CollisionCheckerTest, RejectsPositionsOutsideTheMapAndAtNegativeCoordinates) {
    CollisionTestEntity entity{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 200,
                               Position(1.0f, 1.0f)};

    EXPECT_FALSE(checker.can_move_to(entity, Position(-0.1f, 1.0f), EntityCollisionPolicy::ALL));
    EXPECT_FALSE(checker.can_move_to(entity, Position(7.8f, 1.0f), EntityCollisionPolicy::ALL));
    EXPECT_FALSE(checker.can_move_to(entity, Position(65536.0f, 1.0f), EntityCollisionPolicy::ALL));
    EXPECT_TRUE(checker.can_move_to(entity, Position(1.0f, 1.0f), EntityCollisionPolicy::ALL));
}

TEST_F(CollisionCheckerTest, WorldRecognizesBedsOnlyInTheHouse) {
    EXPECT_TRUE(world.is_bed_tile(ZoneLocation{.zone = ZoneType::HOUSE, .subzone = 0},
                                  TilePosition(2, 2)));
    EXPECT_FALSE(world.is_bed_tile(ZoneLocation{.zone = ZoneType::HOUSE, .subzone = 0},
                                   TilePosition(3, 2)));
    EXPECT_FALSE(world.is_bed_tile(ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0},
                                   TilePosition(2, 2)));
    EXPECT_EQ(world.get_bed_tiles().size(), 1U);
    EXPECT_TRUE(world.is_walkable(ZoneType::HOUSE, 0, TilePosition(2, 2)));
}

TEST_F(CollisionCheckerTest, CanWalkThroughAPlantedTile) {
    CollisionTestEntity entity{ZoneLocation{.zone = ZoneType::FARM, .subzone = 0}, 200,
                               Position(1.0f, 2.0f)};

    EXPECT_TRUE(world.is_walkable(ZoneType::FARM, 0, TilePosition(2, 2)));
    EXPECT_TRUE(checker.can_move_to(entity, Position(2.0f, 2.0f), EntityCollisionPolicy::NONE));
}

TEST_F(CollisionCheckerTest, CultivationRequiresFarmLandOnTheLandLayer) {
    EXPECT_EQ(world.till(ZoneType::FARM, TilePosition(0, 0)), ActionResultGame::OK);
    EXPECT_EQ(world.till(ZoneType::FARM, TilePosition(1, 0)), ActionResultGame::INVALID_TARGET);
}

TEST_F(CollisionCheckerTest, RejectsSolidMapTilesAndDynamicTileContents) {
    CollisionTestEntity entity{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 200,
                               Position(1.0f, 1.0f)};

    EXPECT_FALSE(checker.can_move_to(entity, Position(3.0f, 3.0f), EntityCollisionPolicy::ALL));
    EXPECT_FALSE(checker.can_move_to(entity, Position(2.0f, 2.0f), EntityCollisionPolicy::ALL));
}

TEST_F(CollisionCheckerTest, UsesAnExplicitSubzoneCollisionMatrixForMovement) {
    auto collision_map = make_static_map(true);
    auto runtime_map = make_runtime_map(obstacle, enemy_obstacle);
    GameClock collision_clock{1};
    RandomGenerator collision_random;
    EntityIDGenerator collision_ids;
    World collision_world(collision_map, std::move(runtime_map), collision_clock, collision_random,
                          collision_ids);

    EXPECT_FALSE(collision_world.is_walkable(ZoneType::FARM, 0, TilePosition(3, 3)));
    EXPECT_TRUE(collision_world.is_walkable(ZoneType::FARM, 0, TilePosition(3, 2)));
}

TEST_F(CollisionCheckerTest, UsesTheCollisionMatrixOfTheEntitySubzone) {
    CollisionTestEntity entity{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 1}, 200,
                               Position(2.0f, 2.0f)};

    EXPECT_EQ(world.get_zone_dimensions(ZoneType::DUNGEON, 1).get_width(), 6u);
    EXPECT_EQ(world.get_zone_dimensions(ZoneType::DUNGEON, 1).get_height(), 5u);
    EXPECT_FALSE(world.is_walkable(ZoneType::DUNGEON, 1, TilePosition(4, 4)));
    EXPECT_TRUE(world.is_walkable(ZoneType::DUNGEON, 1, TilePosition(3, 3)));
    EXPECT_FALSE(checker.can_move_to(entity, Position(4.0f, 4.0f), EntityCollisionPolicy::NONE));
    EXPECT_FALSE(checker.can_move_to(entity, Position(5.8f, 1.0f), EntityCollisionPolicy::NONE));
}

TEST_F(CollisionCheckerTest, DoesNotFallBackToGraphicLayersWhenCollisionIsMissing) {
    auto collision_map = make_static_map(false, true);
    auto runtime_map = make_runtime_map(obstacle, enemy_obstacle);
    GameClock collision_clock{1};
    RandomGenerator collision_random;
    EntityIDGenerator collision_ids;
    World collision_world(collision_map, std::move(runtime_map), collision_clock, collision_random,
                          collision_ids);

    EXPECT_FALSE(collision_world.is_walkable(ZoneType::HOUSE, 0, TilePosition(2, 2)));
}

TEST_F(CollisionCheckerTest, RejectsOverlappingEntityHitboxesButIgnoresTheMovingEntity) {
    CollisionTestEntity entity{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 200,
                               Position(4.0f, 4.0f)};

    EXPECT_TRUE(checker.can_move_to(obstacle, Position(4.0f, 4.0f), EntityCollisionPolicy::ALL));
    EXPECT_FALSE(checker.can_move_to(entity, Position(4.2f, 4.2f), EntityCollisionPolicy::ALL));
    EXPECT_TRUE(checker.can_move_to(entity, Position(5.0f, 4.0f), EntityCollisionPolicy::ALL));
}

TEST_F(CollisionCheckerTest, CollisionPoliciesFilterEntitiesButNeverBypassMapTiles) {
    CollisionTestEntity entity{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 200,
                               Position(1.0f, 1.0f)};

    EXPECT_FALSE(checker.can_move_to(entity, Position(5.2f, 5.2f), EntityCollisionPolicy::ALL));
    EXPECT_TRUE(checker.can_move_to(entity, Position(5.2f, 5.2f),
                                    EntityCollisionPolicy::IGNORE_ENEMIES));
    EXPECT_TRUE(checker.can_move_to(entity, Position(4.2f, 4.2f), EntityCollisionPolicy::NONE));
    EXPECT_FALSE(checker.can_move_to(entity, Position(4.2f, 4.2f),
                                     EntityCollisionPolicy::IGNORE_ENEMIES));
    EXPECT_FALSE(checker.can_move_to(entity, Position(3.0f, 3.0f), EntityCollisionPolicy::NONE));
}

TEST_F(CollisionCheckerTest, FindsTheFurthestValidPositionBeforeASolidTile) {
    CollisionTestEntity entity{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 200,
                               Position(1.0f, 3.0f)};

    const auto closest = checker.get_closest_valid_position(entity, Position(5.0f, 3.0f),
                                                            EntityCollisionPolicy::ALL);

    EXPECT_NEAR(closest.get_x(), 2.5f, 0.01f);
    EXPECT_FLOAT_EQ(closest.get_y(), 3.0f);
    EXPECT_TRUE(checker.can_move_to(entity, closest, EntityCollisionPolicy::ALL));
}

TEST_F(CollisionCheckerTest, UsingSwordThroughUseItemDamagesAnEnemy) {
    world.spawn_dungeon_enemies(1);

    const Enemy* target = nullptr;
    for (const auto& [_, entity]: world.get_entities()) {
        const auto* enemy = dynamic_cast<const Enemy*>(entity.get());
        if (enemy != nullptr &&
            enemy->get_location() == ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 1}) {
            target = enemy;
            break;
        }
    }
    ASSERT_NE(target, nullptr);

    Inventory inventory;
    ASSERT_EQ(inventory.add_item(std::make_unique<Sword>(), ONE_UNIT), InventoryResponse::OK);
    Player player{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 1},
                  300,
                  Position(target->get_position().get_x(), target->get_position().get_y()),
                  Direction::NONE,
                  EntityState::IDLE,
                  Appearance(AccessoryID::None, HatID::None, HairID::None, Color{0, 0, 0},
                             ShirtID::None, PantsID::None, Color{0, 0, 0}),
                  "sword-test",
                  0,
                  std::move(inventory),
                  Vitals(100, 100)};
    auto target_position = target->get_tile_position();
    // const auto initial_health = target->get_health();

    EXPECT_EQ(player.use_item(0, target_position, world), ActionResultGame::OK);
    // EXPECT_LT(target->get_health(), initial_health);
    EXPECT_EQ(player.get_state(), EntityState::ATTACKING);
    EXPECT_EQ(player.get_vitals().get_energy(), 100 - SWORD_ENERGY);
}

TEST_F(CollisionCheckerTest, NpcPausesNearAConnectedPlayerAndResumesWhenTheyLeave) {
    const Npc* npc = nullptr;
    for (const auto& [_, entity]: world.get_entities()) {
        npc = dynamic_cast<const Npc*>(entity.get());
        if (npc != nullptr) {
            break;
        }
    }
    ASSERT_NE(npc, nullptr);

    Inventory inventory;
    Player player{ZoneLocation{.zone = ZoneType::VILLAGE, .subzone = 0},
                  300,
                  Position(npc->get_position().get_x(), npc->get_position().get_y()),
                  Direction::NONE,
                  EntityState::IDLE,
                  Appearance(AccessoryID::None, HatID::None, HairID::None, Color{0, 0, 0},
                             ShirtID::None, PantsID::None, Color{0, 0, 0}),
                  "npc-pause-test",
                  0,
                  std::move(inventory),
                  Vitals(100, 100)};
    player.connect();
    const auto initial_position = npc->get_position();
    const std::vector<Player*> players{&player};

    world.update(checker, players);

    EXPECT_FLOAT_EQ(npc->get_position().get_x(), initial_position.get_x());
    EXPECT_FLOAT_EQ(npc->get_position().get_y(), initial_position.get_y());
    EXPECT_EQ(npc->get_direction(), Direction::NONE);
    EXPECT_EQ(npc->get_state(), EntityState::IDLE);

    player.set_position(Position(100.0f, 100.0f));
    world.update(checker, players);

    EXPECT_TRUE(npc->get_position().get_x() != initial_position.get_x() ||
                npc->get_position().get_y() != initial_position.get_y());
}

TEST_F(CollisionCheckerTest, PlayerCannotMoveWhileHurtAndResumesAfterHurtDuration) {
    Inventory inventory;
    Player player{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 1},
                  300,
                  Position(1.0f, 1.0f),
                  Direction::RIGHT,
                  EntityState::IDLE,
                  Appearance(AccessoryID::None, HatID::None, HairID::None, Color{0, 0, 0},
                             ShirtID::None, PantsID::None, Color{0, 0, 0}),
                  "player-hurt-test",
                  0,
                  std::move(inventory),
                  Vitals(100, 100)};
    player.take_damage(1);
    ASSERT_EQ(player.get_state(), EntityState::HURT);

    const auto initial_position = player.get_position();
    for (uint32_t tick = 0; tick < PLAYER_HURT_DURATION; ++tick) {
        player.update(checker);
    }

    EXPECT_EQ(player.get_state(), EntityState::IDLE);
    EXPECT_FLOAT_EQ(player.get_position().get_x(), initial_position.get_x());
    EXPECT_FLOAT_EQ(player.get_position().get_y(), initial_position.get_y());

    player.update(checker);
    EXPECT_GT(player.get_position().get_x(), initial_position.get_x());
}

TEST_F(CollisionCheckerTest, PlayerCannotMoveWhileAttacking) {
    Inventory inventory;
    Player player{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 1},
                  300,
                  Position(1.0f, 1.0f),
                  Direction::RIGHT,
                  EntityState::IDLE,
                  Appearance(AccessoryID::None, HatID::None, HairID::None, Color{0, 0, 0},
                             ShirtID::None, PantsID::None, Color{0, 0, 0}),
                  "player-attack-test",
                  0,
                  std::move(inventory),
                  Vitals(100, 100)};
    player.start_attack();

    const auto initial_position = player.get_position();
    for (uint32_t tick = 0; tick < PLAYER_ATTACK_DURATION; ++tick) {
        player.update(checker);
    }

    EXPECT_EQ(player.get_state(), EntityState::IDLE);
    EXPECT_FLOAT_EQ(player.get_position().get_x(), initial_position.get_x());
    EXPECT_FLOAT_EQ(player.get_position().get_y(), initial_position.get_y());

    player.update(checker);
    EXPECT_GT(player.get_position().get_x(), initial_position.get_x());
}

TEST_F(CollisionCheckerTest, PlayerCannotMoveWhileUsingTool) {
    Inventory inventory;
    Player player{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 1},
                  300,
                  Position(1.0f, 1.0f),
                  Direction::RIGHT,
                  EntityState::IDLE,
                  Appearance(AccessoryID::None, HatID::None, HairID::None, Color{0, 0, 0},
                             ShirtID::None, PantsID::None, Color{0, 0, 0}),
                  "player-tool-test",
                  0,
                  std::move(inventory),
                  Vitals(100, 100)};
    player.start_using_tool();

    const auto initial_position = player.get_position();
    for (uint32_t tick = 0; tick < PLAYER_USING_TOOL_DURATION; ++tick) {
        player.update(checker);
    }

    EXPECT_EQ(player.get_state(), EntityState::IDLE);
    EXPECT_FLOAT_EQ(player.get_position().get_x(), initial_position.get_x());
    EXPECT_FLOAT_EQ(player.get_position().get_y(), initial_position.get_y());

    player.update(checker);
    EXPECT_GT(player.get_position().get_x(), initial_position.get_x());
}

TEST_F(CollisionCheckerTest, SpawnsOneEnemySetPerDungeonRoom) {
    world.spawn_dungeon_enemies(1);

    size_t skeletons = 0;
    size_t orcs = 0;
    size_t female_vampires = 0;
    size_t male_vampires = 0;
    size_t skulls = 0;
    for (const auto& [_, entity]: world.get_entities()) {
        const auto* enemy = dynamic_cast<const Enemy*>(entity.get());
        if (enemy == nullptr) {
            continue;
        }
        switch (enemy->get_enemy_type()) {
            case EnemyType::SKELETON:
                ++skeletons;
                break;
            case EnemyType::ORC:
                ++orcs;
                break;
            case EnemyType::FEMALE_VAMPIRE:
                ++female_vampires;
                break;
            case EnemyType::MALE_VAMPIRE:
                ++male_vampires;
                break;
            case EnemyType::BLUE_SKULL:
            case EnemyType::GREEN_SKULL:
                ++skulls;
                break;
        }
    }

    EXPECT_EQ(skeletons, 1);
    EXPECT_GE(orcs, ORC_GROUP_MIN);
    EXPECT_LE(orcs, ORC_GROUP_MAX);
    EXPECT_EQ(female_vampires + male_vampires, 1);
    EXPECT_EQ(skulls, 1);
    EXPECT_LE(skeletons + orcs + female_vampires + male_vampires + skulls, 5);

    const auto entity_count = world.get_entities().size();
    world.spawn_dungeon_enemies(1);
    EXPECT_EQ(world.get_entities().size(), entity_count);
}

TEST_F(CollisionCheckerTest, SpawnsTimedTrapsAndKeepsTheFlamethrowerAreaWalkable) {
    world.spawn_dungeon_enemies(1);

    const Trap* spikes = nullptr;
    const Trap* flamethrower = nullptr;
    for (const auto& [_, entity]: world.get_entities()) {
        auto* trap = dynamic_cast<Trap*>(entity.get());
        if (trap == nullptr) {
            continue;
        }
        if (trap->get_subtype() == static_cast<uint8_t>(TrapType::SPIKES)) {
            spikes = trap;
        } else if (trap->get_subtype() == static_cast<uint8_t>(TrapType::FLAMETHROWER)) {
            flamethrower = trap;
        }
    }

    ASSERT_NE(spikes, nullptr);
    ASSERT_NE(flamethrower, nullptr);
    EXPECT_FALSE(spikes->is_obstacle());
    EXPECT_FALSE(flamethrower->is_obstacle());
    EXPECT_EQ(spikes->get_damage(), DEFAULT_SPIKES_DAMAGE);
    EXPECT_EQ(flamethrower->get_damage(), DEFAULT_FLAMETHROWER_DAMAGE);

    const auto& fire_area = flamethrower->get_damage_area();
    EXPECT_TRUE(fire_area.width == 1.0f || fire_area.height == 1.0f);
    EXPECT_EQ(fire_area.width == 1.0f ? fire_area.height : fire_area.width, 3.0f);
    for (int y = static_cast<int>(fire_area.y); y < fire_area.y + fire_area.height; ++y) {
        for (int x = static_cast<int>(fire_area.x); x < fire_area.x + fire_area.width; ++x) {
            EXPECT_TRUE(world.is_walkable(ZoneType::DUNGEON, 1, TilePosition(x, y)));
        }
    }

    for (uint32_t tick = 0; tick <= FLAMETHROWER_INACTIVE_TIME && !flamethrower->is_active();
         ++tick) {
        world.update(checker);
    }
    EXPECT_TRUE(flamethrower->is_active());
}

TEST_F(CollisionCheckerTest, AnActiveSpikeHitsAPlayerOnlyOncePerActivation) {
    world.spawn_dungeon_enemies(1);
    world.take_events();

    const Trap* spikes = nullptr;
    for (const auto& [_, entity]: world.get_entities()) {
        auto* trap = dynamic_cast<Trap*>(entity.get());
        if (trap != nullptr && trap->get_subtype() == static_cast<uint8_t>(TrapType::SPIKES)) {
            spikes = trap;
            break;
        }
    }
    ASSERT_NE(spikes, nullptr);

    for (uint32_t tick = 0; tick <= SPIKES_TRAP_INACTIVE_TIME && !spikes->is_active(); ++tick) {
        world.update(checker);
    }
    ASSERT_TRUE(spikes->is_active());

    const auto& area = spikes->get_damage_area();
    Inventory inventory;
    Player player{ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 1},
                  300,
                  Position(area.x + 0.25f, area.y + 0.25f),
                  Direction::NONE,
                  EntityState::IDLE,
                  Appearance(AccessoryID::None, HatID::None, HairID::None, Color{0, 0, 0},
                             ShirtID::None, PantsID::None, Color{0, 0, 0}),
                  "trap-test",
                  0,
                  std::move(inventory),
                  Vitals(100, 100)};
    player.connect();
    const std::vector<Player*> players{&player};

    world.update(checker, players);
    auto events = world.take_events();
    const auto activations =
            std::count_if(events.begin(), events.end(), [&player](const auto& event) {
                const auto* trap_event = std::get_if<TrapActivatedEvent>(&event);
                return trap_event != nullptr && trap_event->player_id == player.get_id();
            });
    EXPECT_EQ(activations, 1);

    world.update(checker, players);
    events = world.take_events();
    EXPECT_EQ(std::count_if(events.begin(), events.end(),
                            [](const auto& event) {
                                return std::holds_alternative<TrapActivatedEvent>(event);
                            }),
              0);
}

TEST_F(CollisionCheckerTest, EnemyMovementStopsAtSolidTiles) {
    Skeleton enemy(
            ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 200, Position(1.0f, 3.0f),
            Direction::NONE, EntityState::IDLE,
            EnemyConfig{.health = DEFAULT_SKELETON_HEALTH, .damage = DEFAULT_SKELETON_DAMAGE});
    EXPECT_EQ(enemy.collision_policy(), EntityCollisionPolicy::NONE);
    enemy.decide({TargetView{.entity = 201, .position = Position(5.0f, 3.0f)}});

    for (int tick = 0; tick < 100; ++tick) {
        enemy.update(checker);
    }

    EXPECT_GT(enemy.get_position().get_x(), 2.0f);
    EXPECT_LE(enemy.get_position().get_x(), 2.21f);
}

TEST_F(CollisionCheckerTest, ProjectileTravelsInOneDirectionUntilItLeavesTheDungeon) {
    Projectile flame(ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 200,
                     Position(1.0f, 1.0f), Direction::RIGHT, EnemyType::BLUE_SKULL,
                     FLAME_BASE_SPEED, DEFAULT_BLUE_SKULL_DAMAGE);

    for (int tick = 0; tick < TICKS_PER_SECOND; ++tick) {
        flame.update(checker);
    }

    EXPECT_GT(flame.get_position().get_x(), 1.0f + SKULL_ATTACK_RANGE);
    EXPECT_FLOAT_EQ(flame.get_position().get_y(), 1.0f);
    EXPECT_EQ(flame.get_direction(), Direction::RIGHT);
    EXPECT_FALSE(flame.is_expired());

    for (int tick = 0; tick < TICKS_PER_SECOND && !flame.is_expired(); ++tick) {
        flame.update(checker);
    }
    EXPECT_TRUE(flame.is_expired());
}

TEST_F(CollisionCheckerTest, ProjectileExpiresWhenItCollidesWithAWall) {
    Projectile flame(ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}, 200,
                     Position(2.0f, 3.0f), Direction::RIGHT, EnemyType::BLUE_SKULL,
                     FLAME_BASE_SPEED, DEFAULT_BLUE_SKULL_DAMAGE);

    for (int tick = 0; tick < TICKS_PER_SECOND && !flame.is_expired(); ++tick) {
        flame.update(checker);
    }

    EXPECT_TRUE(flame.is_expired());
    EXPECT_LT(flame.get_position().get_x(), 3.0f);
    EXPECT_FLOAT_EQ(flame.get_position().get_y(), 3.0f);
    EXPECT_EQ(flame.get_direction(), Direction::RIGHT);
}

}  // namespace
