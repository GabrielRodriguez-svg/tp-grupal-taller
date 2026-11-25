#ifndef __MULTIPLAYER_CODE_SERVER_H__
#define __MULTIPLAYER_CODE_SERVER_H__

#include <string>

#include "../game_operations.h"

namespace ServerOp {
struct MultiplayerCodeDTO {
    std::string code;

    explicit MultiplayerCodeDTO(const std::string& code): code(code) {}
};
}  // namespace ServerOp

#endif  // __MULTIPLAYER_CODE_SERVER_H__
