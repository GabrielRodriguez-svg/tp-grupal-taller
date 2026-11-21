#ifndef __ENTITY_KIND_H__
#define __ENTITY_KIND_H__

#include <cstdint>

enum class EntityKind : uint8_t {
    PLAYER = 0x00,
    ANIMAL = 0x01,
    NPC = 0x02,
    ENEMY = 0x03,
    PROJECTILE = 0x04,
    TRAP = 0x05,
    DROPPED_ITEM = 0x06
};

#endif  // __ENTITY_KIND_H__
