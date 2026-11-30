#include "game/character_pose.h"

static constexpr double UPRIGHT = 0.0;
static constexpr double LYING = 90.0;
static constexpr uint8_t FULL_COLOR = 255;
static constexpr uint8_t HURT_TINT = 110;

CharacterPose CharacterPose::of(EntityState state) {
    switch (state) {
        case EntityState::HURT:
            return CharacterPose{UPRIGHT, FULL_COLOR, HURT_TINT, HURT_TINT};
        case EntityState::SLEEPING:
        case EntityState::UNCONSCIOUS:
        case EntityState::DEAD:
            return CharacterPose{LYING, FULL_COLOR, FULL_COLOR, FULL_COLOR};
        case EntityState::IDLE:
        case EntityState::WALKING:
        case EntityState::USING_TOOL:
        case EntityState::ATTACKING:
            break;
    }
    return CharacterPose{UPRIGHT, FULL_COLOR, FULL_COLOR, FULL_COLOR};
}
