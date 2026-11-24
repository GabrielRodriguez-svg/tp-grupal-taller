#ifndef __SERVER_MSG_H__
#define __SERVER_MSG_H__

#include <utility>
#include <variant>

#include "../game_operations.h"

#include "welcome.h"
#include "zone_info.h"
#include "zone_state.h"

namespace ServerOp {
struct ServerMessage {
    std::variant<WelcomeDTO, ZoneInfoDTO, ZoneStateDTO> message;

    explicit ServerMessage(std::variant<WelcomeDTO, ZoneInfoDTO, ZoneStateDTO>&& message):
            message(std::move(message)) {}
};
}  // namespace ServerOp

#endif  // __SERVER_MSG_H__
