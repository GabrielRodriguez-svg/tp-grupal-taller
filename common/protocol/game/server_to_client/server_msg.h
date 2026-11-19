#ifndef __SERVER_MSG_H__
#define __SERVER_MSG_H__

#include <utility>
#include <variant>

#include "../game_operations.h"

#include "zone_info.h"

namespace ServerOp {
struct ServerMessage {
    std::variant<ZoneInfoDTO> message;

    explicit ServerMessage(std::variant<ZoneInfoDTO>&& message): message(std::move(message)) {}
};
}  // namespace ServerOp

#endif  // __SERVER_MSG_H__
