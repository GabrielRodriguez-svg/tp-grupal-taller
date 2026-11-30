#ifndef __CONTENT_TYPE_H__
#define __CONTENT_TYPE_H__

#include <cstdint>

enum class ContentType : uint8_t {
    NONE = 0x00,
    PLANT = 0x01,
    DECORATION = 0x02,
    ORE = 0x03,
    CHEST = 0x04
};

#endif  // __CONTENT_TYPE_H__
