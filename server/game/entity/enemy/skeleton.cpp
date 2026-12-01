#include "skeleton.h"

#include <cstdint>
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

Skeleton::Skeleton(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
                   EntityState state, EnemyConfig config):
        Enemy(std::move(location), id, std::move(position), direction, state, config,
              EnemyType::SKELETON) {}

float Skeleton::movement_speed() const { return SKELETON_SPEED; }

float Skeleton::stop_distance() const { return SKELETON_STOP_DISTANCE; }

float Skeleton::attack_range() const { return SKELETON_ATTACK_RANGE; }

uint32_t Skeleton::attack_duration() const { return SKELETON_ATTACK_DURATION; }

uint32_t Skeleton::attack_cooldown_ticks() const { return SKELETON_ATTACK_COOLDOWN; }

uint32_t Skeleton::hurt_duration() const { return SKELETON_HURT_DURATION; }

uint8_t Skeleton::get_subtype() const { return static_cast<uint8_t>(type); }

std::optional<uint32_t> Skeleton::revive_delay_ticks() const { return SKELETON_REVIVE_DELAY; }
