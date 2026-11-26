#include "client_message_handler.h"

#include "game.h"


void ClientMessageHandler::operator()(const MoveDTO& dto) {
    // to do {} procesar el movimiento del jugador
}

void ClientMessageHandler::operator()(const UseItemDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const InteractTileDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const InteractEntityDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const SwapSlotsDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const ChestTransferDTO& dto) {
    // to do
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

void ClientMessageHandler::operator()(const DayOkDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const DonateItemDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const DonateCoinsDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const ClientOp::WorldMapDTO& dto) {
    // to do
}

void ClientMessageHandler::operator()(const ClientOp::MultiplayerCodeDTO& dto) {
    // to do
}

void ClientMessageHandler::ClientMessageHandler::operator()(const LeaveGameDTO& dto) {
    game.disconnect(player_name);
}
