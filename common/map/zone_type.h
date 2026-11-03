#ifndef __ZONE_TYPE_H__
#define __ZONE_TYPE_H__

#include <cstdint>

enum class ZoneType : uint8_t {
    FARM = 0x00,
    HOUSE = 0x01,
    VILLAGE = 0x02,
    DUNGEON = 0x03,
    COMUNITY_CENTER = 0x04
};

#endif  // __ZONE_TYPE_H__
