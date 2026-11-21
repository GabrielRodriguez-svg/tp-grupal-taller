#ifndef __ACTION_RESULT_H__
#define __ACTION_RESULT_H__

#include <cstdint>

#include "../game_operations.h"

namespace ServerOp {
enum class ActionResult : uint8_t {
    INVALID_SLOT = 0x01,
    INVALID_TARGET = 0x02,
    TOO_FAR = 0x03,
    NOT_ENOUGHT_ENERGY = 0x04,
    INVENTORY_FULL = 0x05,
    NOT_ENOUGHT_COINS = 0x06,
    NOT_ALLOWED_HERE = 0x07,
    NOT_READY = 0x08,
    NO_TARGET = 0x09,
    UNCONSCIOUS = 0x0A
};
}

#endif  // __ACTION_RESULT_H__
