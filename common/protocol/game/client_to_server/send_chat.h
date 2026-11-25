#ifndef __SEND_CHAT_H__
#define __SEND_CHAT_H__

#include <optional>
#include <string>

#include "kind.h"

struct SendChatDTO {
    KindMessage kind;  // chat_general, privado,
    std::optional<std::string> recipient;
    std::string text;

    // constructor para mensajes no privados
    SendChatDTO(const KindMessage& kind, const std::string& text): kind(kind), text(text) {}

    SendChatDTO(const KindMessage& kind,
                const std::string& recipient,  // el jugador al cual vá dirigido
                const std::string& text):
            kind(kind), recipient(recipient), text(text) {}
};

#endif  // __SEND_CHAT_H__
