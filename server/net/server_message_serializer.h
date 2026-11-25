#ifndef __SERVER_MESSAGE_SERIALIZER_H__
#define __SERVER_MESSAGE_SERIALIZER_H__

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
#include "common/protocol/game/server_to_client/game_completed.h"
#include "common/protocol/game/server_to_client/gift_offer.h"
#include "common/protocol/game/server_to_client/gift_result.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/multiplayer_code.h"
#include "common/protocol/game/server_to_client/players_on_map.h"
#include "common/protocol/game/server_to_client/snapshot.h"
#include "common/protocol/game/server_to_client/tiles_changed.h"
#include "common/protocol/game/server_to_client/welcome.h"
#include "common/protocol/game/server_to_client/world_map.h"
#include "common/protocol/game/server_to_client/zone_info.h"
#include "common/protocol/game/server_to_client/zone_state.h"

#include "server_protocol.h"

class ServerMessageSerializer {
private:
    ServerProtocol& protocol;

public:
    explicit ServerMessageSerializer(ServerProtocol& protocol): protocol(protocol) {}

    /* MAP */

    void operator()(const WelcomeDTO& m);

    void operator()(const ZoneInfoDTO& m);

    void operator()(const ZoneStateDTO& m);

    void operator()(const TilesChangedDTO& m);

    void operator()(const ServerOp::WorldMapDTO& m);

    /* ENTITIES */

    void operator()(const EntityAddedDTO& m);

    void operator()(const EntityRemovedDTO& m);

    void operator()(const SnapshotDTO& m);

    /* PLAYER */

    void operator()(const SelfStatsDTO& m);

    void operator()(const InventoryDTO& m);

    void operator()(const ChestContentDTO& m);

    void operator()(const ClockDTO& m);

    /* DAY */

    void operator()(const DayEndedDTO& m);

    void operator()(const DayOkProgressDTO& m);

    void operator()(const DayStartedDTO& m);

    /* SOCIAL */

    void operator()(const ChatMessageDTO& m);

    void operator()(const GiftOfferDTO& m);

    void operator()(const GiftResultDTO& m);

    /* CENTER STATE & WORLD */

    void operator()(const PlayersOnMapDTO& m);

    void operator()(const CenterStateDTO& m);

    void operator()(const GameCompletedDTO& m);

    void operator()(const ServerOp::MultiplayerCodeDTO& m);

    /* ERROR */

    void operator()(const ActionResultDTO& m);
};

#endif  // __MESSAGE_SERIALIZER_H__
