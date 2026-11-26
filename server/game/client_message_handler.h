#ifndef __CLIENT_MESSAGE_HANDLER_H__
#define __CLIENT_MESSAGE_HANDLER_H__

#include <string>

#include "common/protocol/game/client_to_server/client_msg.h"


class Game;

class ClientMessageHandler {
private:
    Game& game;
    std::string player_name;

public:
    explicit ClientMessageHandler(Game& game, const std::string& player_name):
            game(game), player_name(player_name) {}

    void operator()(const MoveDTO& dto);

    void operator()(const UseItemDTO& dto);

    void operator()(const InteractTileDTO& dto);

    void operator()(const InteractEntityDTO& dto);

    void operator()(const SwapSlotsDTO& dto);

    void operator()(const ChestTransferDTO& dto);

    void operator()(const SendChatDTO& dto);

    void operator()(const GiveGiftDTO& dto);

    void operator()(const AnswerGiftDTO& dto);

    void operator()(const DayOkDTO& dto);

    void operator()(const DonateItemDTO& dto);

    void operator()(const DonateCoinsDTO& dto);

    void operator()(const ClientOp::WorldMapDTO& dto);

    void operator()(const ClientOp::MultiplayerCodeDTO& dto);

    void operator()(const LeaveGameDTO& dto);
};

#endif  // __CLIENT_MESSAGE_HANDLER_H__
