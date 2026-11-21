#ifndef __SEND_CHAT_H__
#define __SEND_CHAT_H__

#include <cstdint>
#include <string>
#include <utility>

#include "../game_operations.h"

#include "kind.h"

namespace ClientOp {
struct SendChatDTO {
    ClientOp::GameOperations operation;
    ClientOp::KindMessage kind;
    uint16_t size_recipient;
    // recipient
    std::string text;

    SendChatDTO(const ClientOp::GameOperations& oper, const ClientOp::KindMessage& kind,
                uint16_t size_recipient,
                // recipient,
                std::string&& text):
            operation(oper), kind(kind), size_recipient(size_recipient), text(std::move(text)) {}
};
}  // namespace ClientOp

#endif  // __SEND_CHAT_H__
