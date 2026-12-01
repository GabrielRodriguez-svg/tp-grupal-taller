#include "orc.h"

#include <cstdint>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_state.h"
#include "common/loader/enemy_config.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "server/game/dungeon_rules.h"
#include "server/game/entity/enemy/enemy.h"
#include "server/game/entity/position.h"
#include "server/game/inventory/item/drop.h"
#include "server/game/map/zone_location.h"
#include "server/game/random_generator.h"

Orc::Orc(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
         EntityState state, EnemyConfig config):
        Enemy(std::move(location), id, std::move(position), direction, state, config,
              EnemyType::ORC) {}

float Orc::movement_speed() const { return ORC_SPEED; }

float Orc::stop_distance() const { return ORC_STOP_DISTANCE; }

float Orc::attack_range() const { return ORC_ATTACK_RANGE; }

uint32_t Orc::attack_duration() const { return ORC_ATTACK_DURATION; }

uint32_t Orc::attack_cooldown_ticks() const { return ORC_ATTACK_COOLDOWN; }

uint32_t Orc::hurt_duration() const { return ORC_HURT_DURATION; }

uint8_t Orc::get_subtype() const { return static_cast<uint8_t>(type); }

std::vector<Drop> Orc::roll_drops(RandomGenerator& generator) const {
    auto drops = Enemy::roll_drops(generator);
    if (!generator.get_random_bool(DungeonRules{}.orc_silver_drop_chance)) {
        return drops;
    }
    drops.push_back(
            {.type = ItemType::ORE, .subtype = static_cast<uint8_t>(OreType::SILVER), .amount = 1});
    return drops;
}
