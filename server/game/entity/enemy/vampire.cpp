#include "vampire.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_state.h"
#include "common/loader/enemy_config.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "server/game/entity/enemy/enemy.h"
#include "server/game/entity/position.h"
#include "server/game/map/zone_location.h"

Vampire::Vampire(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
                 EntityState state, EnemyConfig config, EnemyType vampire_type):
        Enemy(std::move(location), id, std::move(position), direction, state, config,
              vampire_type) {}

float Vampire::movement_speed() const {
    if (type == EnemyType::FEMALE_VAMPIRE) {
        return VAMPIRE_FEMALE_SPEED * (frenzy ? VAMPIRE_FRENZY_FACTOR : 1.0f);
    }
    return VAMPIRE_MALE_SPEED;
}

float Vampire::stop_distance() const { return VAMPIRE_STOP_DISTANCE; }

float Vampire::attack_range() const { return VAMPIRE_ATTACK_RANGE; }

uint32_t Vampire::attack_duration() const { return VAMPIRE_ATTACK_DURATION; }

uint32_t Vampire::attack_cooldown_ticks() const { return VAMPIRE_ATTACK_COOLDOWN; }

uint32_t Vampire::hurt_duration() const { return VAMPIRE_HURT_DURATION; }

uint8_t Vampire::get_subtype() const { return static_cast<uint8_t>(type); }

uint16_t Vampire::get_damage() const {
    if (type != EnemyType::MALE_VAMPIRE || !frenzy) {
        return damage;
    }
    return static_cast<uint16_t>(std::min<uint32_t>(
            static_cast<uint32_t>(damage) * static_cast<uint32_t>(VAMPIRE_FRENZY_FACTOR),
            std::numeric_limits<uint16_t>::max()));
}

std::optional<uint32_t> Vampire::revive_delay_ticks() const {
    return blooded ? std::optional<uint32_t>(VAMPIRE_REVIVE_DELAY) : std::nullopt;
}
