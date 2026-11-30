#include <algorithm>
#include <cstdint>
#include <type_traits>
#include <variant>

#include <gtest/gtest.h>

#include "../../../../common/constants.h"
#include "../../../../common/entity/enemy_type.h"
#include "../../../../common/entity/entity_flags.h"
#include "../../../../common/protocol/game/direction.h"
#include "../../../../common/protocol/inventory/ore_type.h"
#include "../../../../server/game/entity/enemy/enemy.h"
#include "../../../../server/game/entity/enemy/orc.h"
#include "../../../../server/game/entity/enemy/skeleton.h"
#include "../../../../server/game/entity/enemy/skull.h"
#include "../../../../server/game/entity/enemy/vampire.h"
#include "../../../../server/game/entity/position.h"
#include "../../../../server/game/inventory/item/drop.h"
#include "../../../../server/game/random_generator.h"
#include "common/entity/entity_state.h"
#include "common/loader/enemy_config.h"
#include "common/map/zone_type.h"
#include "server/game/entity/enemy/enemy_attack.h"
#include "server/game/entity/enemy/target_view.h"
#include "server/game/map/zone_location.h"

namespace {

static_assert(std::is_abstract_v<Enemy>);
static_assert(!std::is_abstract_v<Skeleton>);
static_assert(!std::is_abstract_v<Orc>);
static_assert(!std::is_abstract_v<Vampire>);
static_assert(!std::is_abstract_v<Skull>);

ZoneLocation dungeon_location() { return ZoneLocation{.zone = ZoneType::DUNGEON, .subzone = 0}; }

EnemyConfig config(uint16_t health, uint16_t damage) {
    return EnemyConfig{.health = health, .damage = damage};
}

TEST(EnemyBehaviorTest, SkeletonCanDieAndBeRestoredToItsConfiguredHealth) {

    // se crea el esqueleto con 30 de vida
    Skeleton skeleton(dungeon_location(), 1, Position(1.0f, 1.0f), Direction::NONE,
                      EntityState::IDLE, config(30, 5));

    skeleton.take_damage(30);
    EXPECT_TRUE(skeleton.is_dead());
    EXPECT_EQ(skeleton.revive_delay_ticks(), SKELETON_REVIVE_DELAY);

    skeleton.revive();

    EXPECT_FALSE(skeleton.is_dead());
    EXPECT_EQ(skeleton.get_health(), 30);
    EXPECT_EQ(skeleton.get_state(), EntityState::IDLE);
}

TEST(EnemyBehaviorTest, SkeletonCanDropGoldAtTheDungeonRate) {
    Skeleton skeleton(dungeon_location(), 7, Position(1.0f, 1.0f), Direction::NONE,
                      EntityState::IDLE, config(DEFAULT_SKELETON_HEALTH, DEFAULT_SKELETON_DAMAGE));
    uint32_t gold_drops = 0;
    constexpr uint32_t rolls = 1000;

    for (uint32_t seed = 0; seed < rolls; ++seed) {
        RandomGenerator generator(seed);
        const auto drops = skeleton.roll_drops(generator);
        gold_drops += !drops.empty();
        if (!drops.empty()) {
            ASSERT_EQ(drops.size(), 1);
            EXPECT_EQ(drops.front().subtype, static_cast<uint8_t>(OreType::GOLD));
        }
    }

    EXPECT_NEAR(static_cast<double>(gold_drops) / rolls, 0.20, 0.05);
}

TEST(EnemyBehaviorTest, OrcSilverDropsUseTheConfiguredTwentyPercentChance) {
    Orc orc(dungeon_location(), 2, Position(1.0f, 1.0f), Direction::NONE, EntityState::IDLE,
            config(DEFAULT_ORC_HEALTH, DEFAULT_ORC_DAMAGE));
    bool saw_drop = false;
    bool saw_no_drop = false;
    for (uint32_t seed = 0; seed < 100; ++seed) {
        RandomGenerator generator(seed);
        const auto drops = orc.roll_drops(generator);
        saw_drop = saw_drop || !drops.empty();
        saw_no_drop = saw_no_drop || drops.empty();
        EXPECT_LE(drops.size(), 2);
        const auto silver_drop = std::find_if(drops.begin(), drops.end(), [](const Drop& drop) {
            return drop.subtype == static_cast<uint8_t>(OreType::SILVER);
        });
        if (silver_drop != drops.end()) {
            EXPECT_EQ(silver_drop->amount, 1);
        }
    }

    EXPECT_FLOAT_EQ(ORC_SILVER_DROP_CHANCE, 0.20f);
    EXPECT_TRUE(saw_drop);
    EXPECT_TRUE(saw_no_drop);
}

TEST(EnemyBehaviorTest, VampireFrenzyFlagAndMaleDamageDouble) {
    Vampire male(dungeon_location(), 3, Position(1.0f, 1.0f), Direction::NONE, EntityState::IDLE,
                 config(80, 15), EnemyType::MALE_VAMPIRE);
    male.activate_frenzy();

    EXPECT_EQ(male.get_damage(), 30);
    EXPECT_NE(male.flags() & static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_FRENZY), 0);

    male.decide({TargetView{.entity = 20, .position = Position(1.5f, 1.5f)}});
    const auto attack = male.try_attack();
    ASSERT_TRUE(attack.has_value());
    ASSERT_TRUE(std::holds_alternative<MeleeAttack>(*attack));
    EXPECT_EQ(std::get<MeleeAttack>(*attack).damage, 30);
}

TEST(EnemyBehaviorTest, MeleeAttackIsAvailableThroughTheEnemyInterface) {
    Orc orc(dungeon_location(), 8, Position(1.0f, 1.0f), Direction::NONE, EntityState::IDLE,
            config(DEFAULT_ORC_HEALTH, DEFAULT_ORC_DAMAGE));
    Enemy& enemy = orc;
    enemy.decide({TargetView{.entity = 20, .position = Position(1.5f, 1.5f)}});

    const auto attack = enemy.try_attack();

    ASSERT_TRUE(attack.has_value());
    ASSERT_TRUE(std::holds_alternative<MeleeAttack>(*attack));
    EXPECT_EQ(std::get<MeleeAttack>(*attack).damage, DEFAULT_ORC_DAMAGE);
}

TEST(EnemyBehaviorTest, BloodedVampireHasAReviveDelayAndTheBloodedFlag) {
    Vampire vampire(dungeon_location(), 4, Position(1.0f, 1.0f), Direction::NONE, EntityState::IDLE,
                    config(80, 10), EnemyType::FEMALE_VAMPIRE);
    vampire.take_damage(80);
    vampire.mark_blooded();

    EXPECT_EQ(vampire.revive_delay_ticks(), VAMPIRE_REVIVE_DELAY);
    EXPECT_NE(vampire.flags() & static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_BLOODED), 0);

    vampire.revive();
    EXPECT_EQ(vampire.flags() & static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_BLOODED), 0);
}

TEST(EnemyBehaviorTest, SkullsAreInvulnerableAndGreenFlamesAreSlowerAndStronger) {
    Skull blue(dungeon_location(), 5, Position(1.0f, 1.0f), Direction::NONE, EntityState::IDLE,
               config(NONE_HEALTH, DEFAULT_BLUE_SKULL_DAMAGE), EnemyType::BLUE_SKULL);
    Skull green(dungeon_location(), 6, Position(1.0f, 1.0f), Direction::NONE, EntityState::IDLE,
                config(NONE_HEALTH, DEFAULT_GREEN_SKULL_DAMAGE), EnemyType::GREEN_SKULL);
    blue.take_damage(100);
    green.take_damage(100);
    EXPECT_FALSE(blue.is_dead());
    EXPECT_FALSE(green.is_dead());

    blue.set_target(Position(2.0f, 1.0f));
    green.set_target(Position(2.0f, 1.0f));
    const auto blue_attack = blue.try_attack();
    const auto green_attack = green.try_attack();
    ASSERT_TRUE(blue_attack.has_value());
    ASSERT_TRUE(green_attack.has_value());
    ASSERT_TRUE(std::holds_alternative<ProjectileAttack>(*blue_attack));
    ASSERT_TRUE(std::holds_alternative<ProjectileAttack>(*green_attack));

    const auto& blue_flame = std::get<ProjectileAttack>(*blue_attack);
    const auto& green_flame = std::get<ProjectileAttack>(*green_attack);
    EXPECT_FLOAT_EQ(blue_flame.speed, FLAME_BASE_SPEED);
    EXPECT_FLOAT_EQ(green_flame.speed, FLAME_BASE_SPEED * FLAME_GREEN_SPEED_FACTOR);
    EXPECT_EQ(green_flame.damage, blue_flame.damage * FLAME_GREEN_DAMAGE_FACTOR);
}

}  // namespace
