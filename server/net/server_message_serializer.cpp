#include "server_message_serializer.h"


void ServerMessageSerializer::operator()(const WelcomeDTO& m) { protocol.send_welcome(m); }

void ServerMessageSerializer::operator()(const ZoneInfoDTO& m) { protocol.send_zone_info(m); }

void ServerMessageSerializer::operator()(const ZoneStateDTO& m) { protocol.send_zone_state(m); }

void ServerMessageSerializer::operator()(const TilesChangedDTO& m) {
    protocol.send_tiles_changed(m);
}

void ServerMessageSerializer::operator()(const ServerOp::WorldMapDTO& m) {
    protocol.send_world_map(m);
}

void ServerMessageSerializer::operator()(const EntityAddedDTO& m) { protocol.send_entity_added(m); }

void ServerMessageSerializer::operator()(const EntityRemovedDTO& m) {
    protocol.send_entity_removed(m);
}

void ServerMessageSerializer::operator()(const SnapshotDTO& m) { protocol.send_snapshot(m); }

void ServerMessageSerializer::operator()(const SelfStatsDTO& m) { protocol.send_self_stats(m); }

void ServerMessageSerializer::operator()(const InventoryDTO& m) { protocol.send_inventory(m); }

void ServerMessageSerializer::operator()(const ChestContentDTO& m) {
    protocol.send_chest_content(m);
}

void ServerMessageSerializer::operator()(const ClockDTO& m) { protocol.send_clock(m); }

void ServerMessageSerializer::operator()(const DayEndedDTO& m) { protocol.send_day_ended(m); }

void ServerMessageSerializer::operator()(const DayOkProgressDTO& m) {
    protocol.send_day_ok_progress(m);
}

void ServerMessageSerializer::operator()(const DayStartedDTO& m) { protocol.send_day_started(m); }

void ServerMessageSerializer::operator()(const ChatMessageDTO& m) { protocol.send_chat_message(m); }

void ServerMessageSerializer::operator()(const GiftOfferDTO& m) { protocol.send_gift_offer(m); }

void ServerMessageSerializer::operator()(const GiftResultDTO& m) { protocol.send_gift_result(m); }

void ServerMessageSerializer::operator()(const PlayersOnMapDTO& m) {
    protocol.send_player_on_map(m);
}

void ServerMessageSerializer::operator()(const CenterStateDTO& m) { protocol.send_center_state(m); }

void ServerMessageSerializer::operator()(const GameCompletedDTO& _) {
    protocol.send_game_completed();
}

void ServerMessageSerializer::operator()(const ServerOp::MultiplayerCodeDTO& m) {
    protocol.send_multiplayer_code(m);
}

void ServerMessageSerializer::operator()(const ActionResultDTO& m) {
    protocol.send_action_result(m);
}
