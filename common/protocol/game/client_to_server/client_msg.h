#ifndef __CLIENT_MSG_H__
#define __CLIENT_MSG_H__

#include <string>
#include <variant>

#include "common/protocol/game/client_to_server/answer_gift.h"
#include "common/protocol/game/client_to_server/chest_transfer.h"
#include "common/protocol/game/client_to_server/day_ok.h"
#include "common/protocol/game/client_to_server/donate_coins.h"
#include "common/protocol/game/client_to_server/donate_item.h"
#include "common/protocol/game/client_to_server/give_gift.h"
#include "common/protocol/game/client_to_server/interact_entity.h"
#include "common/protocol/game/client_to_server/interact_tile.h"
#include "common/protocol/game/client_to_server/leave_game.h"
#include "common/protocol/game/client_to_server/move.h"
#include "common/protocol/game/client_to_server/multiplayer_code.h"
#include "common/protocol/game/client_to_server/send_chat.h"
#include "common/protocol/game/client_to_server/swap_slots.h"
#include "common/protocol/game/client_to_server/use_item.h"
#include "common/protocol/game/client_to_server/world_map.h"


using ClientVariant =
        std::variant<std::monostate, MoveDTO, UseItemDTO, InteractTileDTO, InteractEntityDTO,
                     SwapSlotsDTO, ChestTransferDTO, SendChatDTO, GiveGiftDTO, AnswerGiftDTO,
                     DayOkDTO, DonateItemDTO, DonateCoinsDTO, ClientOp::WorldMapDTO,
                     ClientOp::MultiplayerCodeDTO, LeaveGameDTO>;

struct ClientMessage {
    std::string player;  // el cliente que mandó el mensaje
    ClientVariant message;

    ClientMessage() = default;

    ClientMessage(const std::string& player, ClientVariant message):
            player(player), message(message) {}
};

#endif  // __CLIENT_MSG_H__
