#ifndef CLIENT_CLIENT_REQUEST_H_
#define CLIENT_CLIENT_REQUEST_H_

#include <variant>

#include "common/protocol/game/client_to_server/move.h"
#include "common/protocol/game/client_to_server/req_multiplayer_code.h"

using ClientRequest = std::variant<ClientOp::MoveDTO, ClientOp::MultiplayerCodeDTO>;

#endif  // CLIENT_CLIENT_REQUEST_H_
