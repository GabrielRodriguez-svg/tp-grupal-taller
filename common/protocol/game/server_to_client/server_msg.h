#ifndef __SERVER_MSG_H__
#define __SERVER_MSG_H__

#include <utility>
#include <variant>

#include "common/protocol/game/server_to_client/action_result.h"
#include "common/protocol/game/server_to_client/center_state.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "common/protocol/game/server_to_client/chest_content.h"
#include "common/protocol/game/server_to_client/clock.h"
#include "common/protocol/game/server_to_client/day_ended.h"
#include "common/protocol/game/server_to_client/day_ok_progress.h"
#include "common/protocol/game/server_to_client/day_started.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/entity_removed.h"
#include "common/protocol/game/server_to_client/gift_offer.h"
#include "common/protocol/game/server_to_client/gift_result.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/multiplayer_code.h"
#include "common/protocol/game/server_to_client/players_on_map.h"
#include "common/protocol/game/server_to_client/self_stats.h"
#include "common/protocol/game/server_to_client/snapshot.h"
#include "common/protocol/game/server_to_client/tiles_changed.h"
#include "common/protocol/game/server_to_client/welcome.h"
#include "common/protocol/game/server_to_client/world_map.h"

#include "zone_info.h"
#include "zone_state.h"


struct ServerMessage {
    std::variant<WelcomeDTO, ZoneInfoDTO, ZoneStateDTO, TilesChangedDTO, ServerOp::WorldMapDTO,
                 EntityAddedDTO, EntityRemovedDTO, SnapshotDTO, SelfStatsDTO, InventoryDTO,
                 ChestContentDTO, ClockDTO, DayEndedDTO, DayOkProgressDTO, DayStartedDTO,
                 ChatMessageDTO, GiftOfferDTO, GiftResultDTO, PlayersOnMapDTO, CenterStateDTO,
                 ServerOp::MultiplayerCodeDTO, ActionResultDTO>
            message;

    explicit ServerMessage(
            std::variant<WelcomeDTO, ZoneInfoDTO, ZoneStateDTO, TilesChangedDTO,
                         ServerOp::WorldMapDTO, EntityAddedDTO, EntityRemovedDTO, SnapshotDTO,
                         SelfStatsDTO, InventoryDTO, ChestContentDTO, ClockDTO, DayEndedDTO,
                         DayOkProgressDTO, DayStartedDTO, ChatMessageDTO, GiftOfferDTO,
                         GiftResultDTO, PlayersOnMapDTO, CenterStateDTO,
                         ServerOp::MultiplayerCodeDTO, ActionResultDTO>&& message):
            message(std::move(message)) {}
};

#endif  // __SERVER_MSG_H__
