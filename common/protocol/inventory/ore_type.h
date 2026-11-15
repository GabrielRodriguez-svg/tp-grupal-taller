#ifndef __ORE_TYPE_H__
#define __ORE_TYPE_H__

#include <cstdint>

enum class OreType : uint8_t {
    COAL = 0x01,
    LAPIS_LAZULI = 0x02,
    SILVER = 0x03,
    GOLD = 0x04,
};

#endif  // __ORE_TYPE_H__
