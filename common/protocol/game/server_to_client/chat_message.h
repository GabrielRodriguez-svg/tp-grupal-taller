#ifndef __CHAT_MESSAGE_H__
#define __CHAT_MESSAGE_H__

#include <string>

#include "common/protocol/game/client_to_server/kind.h"

struct ChatMessageDTO {
    KindMessage kind;
    std::string sender;  // el nombre del jugador que lo mandó
    std::string text;

    ChatMessageDTO(const KindMessage& kind, const std::string& sender, const std::string& text):
            kind(kind), sender(sender), text(text) {}
};

#endif  // __CHAT_MESSAGE_H__
