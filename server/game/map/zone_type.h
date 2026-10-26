#ifndef __ZONE_TYPE_H__
#define __ZONE_TYPE_H__

#include <cstdint>
enum class ZoneType : uint8_t {
    FARM,
    HOUSE,
    VILLAGE,
    DUNGEON  // por el momento tratamos solo con 1 nivel
};

#endif  // __ZONE_TYPE_H__
