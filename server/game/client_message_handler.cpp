#include "client_message_handler.h"

#include "game.h"


void ClientMessageHandler::operator()(const MoveDTO& dto) { game.move(player_name, dto.direction); }

void ClientMessageHandler::operator()(const UseItemDTO& dto) {
    game.use_item(player_name, dto.slot, dto.x_tile_position, dto.y_tile_position);
}

void ClientMessageHandler::operator()(const InteractTileDTO& dto) {
    game.interact_tile(player_name, dto.x_tile_position, dto.y_tile_position);
}

void ClientMessageHandler::operator()(const InteractEntityDTO& dto) {
    game.interact_entity(player_name, dto.entity);
}

void ClientMessageHandler::operator()(const SwapSlotsDTO& dto) {
    game.swap_slots(player_name, dto.sloat_a, dto.sloat_b);
}

void ClientMessageHandler::operator()(const ChestTransferDTO& dto) {
    game.chest_transfer(player_name, dto.x_tile_position, dto.y_tile_position, dto.is_from_chest,
                        dto.slot, dto.amount);
}

void ClientMessageHandler::operator()(const SendChatDTO& dto) {
    game.send_chat(player_name, dto.text, dto.kind, dto.recipient);
}

void ClientMessageHandler::operator()(const GiveGiftDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const AnswerGiftDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const DayOkDTO& dto) { game.day_ok(player_name); }

void ClientMessageHandler::operator()(const DonateItemDTO& dto) {
    game.donate_item(player_name, dto.slot, dto.amount);
}

void ClientMessageHandler::operator()(const DonateCoinsDTO& dto) {
    game.donate_coins(player_name, dto.amount);
}

void ClientMessageHandler::operator()(const ClientOp::WorldMapDTO& dto) {
    game.world_map(player_name, dto.subscribe);
}

void ClientMessageHandler::operator()(const ClientOp::MultiplayerCodeDTO& dto) {
    game.multiplayer_code(player_name);
}

void ClientMessageHandler::ClientMessageHandler::operator()(const LeaveGameDTO& dto) {
    game.disconnect(player_name);
}
