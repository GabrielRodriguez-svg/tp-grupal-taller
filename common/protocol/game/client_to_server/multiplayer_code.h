#ifndef __MULTIPLAYER_CODE_CLIENT_H__
#define __MULTIPLAYER_CODE_CLIENT_H__

#include "../game_operations.h"

// éste struct no contiene nada; solamente es para que concuerde con las demás
// request del server protocol

namespace ClientOp {
struct MultiplayerCodeDTO {
    MultiplayerCodeDTO() {}
};
}  // namespace ClientOp

#endif  // __MULTIPLAYER_CODE_CLIENT_H__
