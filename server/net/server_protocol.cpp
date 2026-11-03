#include "server_protocol.h"

#include <optional>

ServerProtocol::ServerProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

void ServerProtocol::send_snapshot(const Snapshot& snap) {}

Operation ServerProtocol::recv_operation() {
    auto oper = recv_uint8_t();
    return static_cast<Operation>(oper);
}

CreateRequestDTO ServerProtocol::recv_create_request() {
    std::string game_name;
    std::string character_name;
    recv_string(game_name);
    recv_string(character_name);

    auto map_id = static_cast<MapID>(recv_uint16_t());
    auto hairstyle = static_cast<HairID>(recv_uint8_t());
    auto accessory = static_cast<AccessoryID>(recv_uint8_t());
    auto hat = static_cast<HatID>(recv_uint8_t());
    auto pants = static_cast<PantsID>(recv_uint8_t());
    auto shirt = static_cast<ShirtID>(recv_uint8_t());

    AppearanceDTO appear_dto(hairstyle, accessory, hat, pants, shirt);

    return CreateRequestDTO(std::move(game_name), std::move(character_name), std::move(map_id),
                            std::move(appear_dto));
}

std::optional<CreateRequestDTO> ServerProtocol::recv_request() {
    recv_operation();
    recv_create_request();
    return std::nullopt;
}
