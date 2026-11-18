#ifndef __KIND_H__
#define __KIND_H__

#include <cstdint>

#include "../game_operations.h"

namespace ClientOp {
enum class KindMessage : uint8_t { BROADCAST = 0x00, PRIVATE = 0x01, NPC_COMMAND = 0x02 };
}

#endif  // __KIND_H__
