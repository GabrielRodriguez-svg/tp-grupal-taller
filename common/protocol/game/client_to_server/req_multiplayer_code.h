#ifndef __REQ_MULTIPLAYER_CODE_H__
#define __REQ_MULTIPLAYER_CODE_H__

#include "../game_operations.h"

namespace ClientOp {
struct MultiplayerCodeDTO {
    ClientOp::GameOperations operation;

    explicit MultiplayerCodeDTO(const ClientOp::GameOperations& oper): operation(oper) {}
};
}  // namespace ClientOp


#endif  // __REQ_MULTIPLAYER_CODE_H__
