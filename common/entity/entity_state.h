#ifndef __ENTITY_STATE_H__
#define __ENTITY_STATE_H__

#include <cstdint>

enum class EntityState : uint8_t {
    IDLE = 0x00,
    WALKING = 0x01,
    USING_TOOL = 0x02,
    ATTACKING = 0x03,
    HURT = 0x04,
    SLEEPING = 0x05,
    UNCONSCIOUS = 0x06,
    DEADE = 0x07
};

#endif  // __ENTITY_STATE_H__
