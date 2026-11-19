#ifndef __ENTITY_REMOVED_REASON_H__
#define __ENTITY_REMOVED_REASON_H__

#include <cstdint>

enum class EntityRemovedReason : uint8_t {
    LEFT_ZONE = 0x00,
    DIED = 0x01,
    DISCONNECTED = 0x02,
    COLLECTED = 0x03,
    SOLD = 0x04

};

#endif  // __ENTITY_REMOVED_REASON_H__
