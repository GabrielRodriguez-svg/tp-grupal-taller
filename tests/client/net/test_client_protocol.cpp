#include <deque>
#include <memory>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "client/net/client_protocol.h"
#include "common/socket_closed_error.h"

#include "fake_stream.h"

class ClientProtocolTest: public ::testing::Test {
protected:
    std::vector<uint8_t> written;
    std::deque<uint8_t> to_read;
    ClientProtocol protocol;

    ClientProtocolTest(): protocol(std::make_unique<FakeStream>(written, to_read)) {}
};

TEST_F(ClientProtocolTest, UseItemSeEnviaConSuOpcodeSlotYTile) {
    protocol.send_request(UseItemDTO(2, 5, 7));

    // opcode 0x11, slot, x (2 bytes big-endian), y (2 bytes big-endian)
    const std::vector<uint8_t> expected = {0x11, 0x02, 0x00, 0x05, 0x00, 0x07};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, InteractTileSeEnviaConSuOpcodeYTile) {
    protocol.send_request(InteractTileDTO(300, 4));

    const std::vector<uint8_t> expected = {0x12, 0x01, 0x2C, 0x00, 0x04};  // 300 = 0x012C
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, ActionResultSeDecodificaConLaAccionYElEstado) {
    to_read = {0x91, 0x11, 0x03};  // ACTION_RESULT de un USE_ITEM rechazado por TOO_FAR

    const ServerMessage message = protocol.recv_message();

    const auto* result = std::get_if<ActionResultDTO>(&message.message);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(static_cast<uint8_t>(result->opcode), 0x11);
    EXPECT_EQ(result->status, ActionResult::TOO_FAR);
}

TEST_F(ClientProtocolTest, SiElCanalSeCierraSinBytesLanzaSocketClosedError) {
    EXPECT_THROW(protocol.recv_message(), SocketClosedError);
}

// ---- lo que el cliente envía ----

TEST_F(ClientProtocolTest, MoveSeEnviaConLaDireccion) {
    protocol.send_request(MoveDTO(Direction::LEFT));

    const std::vector<uint8_t> expected = {0x10, 0x03};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, ChatBroadcastSeEnviaConTipoYTexto) {
    protocol.send_request(SendChatDTO(KindMessage::BROADCAST, "hola"));

    // opcode, tipo, tamaño del texto (2 bytes) y texto
    const std::vector<uint8_t> expected = {0x16, 0x00, 0x00, 0x04, 'h', 'o', 'l', 'a'};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, ChatPrivadoSeEnviaConElDestinatarioAntesDelTexto) {
    protocol.send_request(SendChatDTO(KindMessage::PRIVATE, "ana", "hola"));

    const std::vector<uint8_t> expected = {0x16, 0x01, 0x00, 0x03, 'a', 'n', 'a',
                                           0x00, 0x04, 'h',  'o',  'l', 'a'};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, DayOkLeaveGameYCodigoMultijugadorSoloLlevanSuOpcode) {
    protocol.send_request(DayOkDTO{});
    protocol.send_request(LeaveGameDTO{});
    protocol.send_request(ClientOp::MultiplayerCodeDTO{});

    const std::vector<uint8_t> expected = {0x19, 0x1E, 0x1D};
    EXPECT_EQ(written, expected);
}

// ---- lo que el cliente recibe ----

TEST_F(ClientProtocolTest, ZoneStateDecodificaTodosLosTilesDinamicos) {
    to_read = {0x82, 0x00, 0x02,                                 // ZONE_STATE, 2 tiles
               0x00, 0x05, 0x00, 0x07, 0x01, 0x02, 0x03, 0x09,   // x=5 y=7 PLANT sub 2 fase 3
               0x01, 0x00, 0x00, 0x02, 0x03, 0x01, 0x00, 0x00};  // x=256 y=2 ORE sub 1

    const ServerMessage message = protocol.recv_message();

    const auto* state = std::get_if<ZoneStateDTO>(&message.message);
    ASSERT_NE(state, nullptr);
    ASSERT_EQ(state->tiles.size(), 2u);

    EXPECT_EQ(state->tiles[0].x_tile_position, 5);
    EXPECT_EQ(state->tiles[0].y_tile_position, 7);
    EXPECT_EQ(state->tiles[0].type, ContentType::PLANT);
    EXPECT_EQ(state->tiles[0].sub_type, 2);
    EXPECT_EQ(state->tiles[0].grow_state, 3);
    EXPECT_EQ(state->tiles[0].flags, 0x09);

    EXPECT_EQ(state->tiles[1].x_tile_position, 256);
    EXPECT_EQ(state->tiles[1].type, ContentType::ORE);
}

TEST_F(ClientProtocolTest, TilesChangedDecodificaLosTilesModificados) {
    to_read = {0x83, 0x00, 0x01, 0x00, 0x04, 0x00, 0x04, 0x00, 0x00, 0x00, 0x01};  // tile arado

    const ServerMessage message = protocol.recv_message();

    const auto* changed = std::get_if<TilesChangedDTO>(&message.message);
    ASSERT_NE(changed, nullptr);
    ASSERT_EQ(changed->all_tiles_changed.size(), 1u);
    EXPECT_EQ(changed->all_tiles_changed[0].type, ContentType::NONE);
    EXPECT_EQ(changed->all_tiles_changed[0].flags, 0x01);
}

TEST_F(ClientProtocolTest, ChatMessageDecodificaTipoEmisorYTexto) {
    to_read = {0x8E, 0x00,                       // CHAT_MESSAGE, BROADCAST
               0x00, 0x03, 'a', 'n', 'a',        // emisor
               0x00, 0x04, 'h', 'o', 'l', 'a'};  // texto

    const ServerMessage message = protocol.recv_message();

    const auto* chat = std::get_if<ChatMessageDTO>(&message.message);
    ASSERT_NE(chat, nullptr);
    EXPECT_EQ(chat->kind, KindMessage::BROADCAST);
    EXPECT_EQ(chat->sender, "ana");
    EXPECT_EQ(chat->text, "hola");
}

TEST_F(ClientProtocolTest, EntityRemovedDecodificaLaEntidadYElMotivo) {
    to_read = {0x85, 0x00, 0x07, 0x01};  // ENTITY_REMOVED, entidad 7, DIED

    const ServerMessage message = protocol.recv_message();

    const auto* removed = std::get_if<EntityRemovedDTO>(&message.message);
    ASSERT_NE(removed, nullptr);
    EXPECT_EQ(removed->entity, 7);
    EXPECT_EQ(static_cast<uint8_t>(removed->reason), 0x01);
}

// ---- errores ----

TEST_F(ClientProtocolTest, UnMensajeCortadoLanzaSocketClosedError) {
    to_read = {0x91, 0x11};  // ACTION_RESULT al que le falta el estado

    EXPECT_THROW(protocol.recv_message(), SocketClosedError);
}

TEST_F(ClientProtocolTest, UnOpcodeDesconocidoLanzaUnaExcepcion) {
    to_read = {0xFF};

    EXPECT_THROW(protocol.recv_message(), std::runtime_error);
}

TEST_F(ClientProtocolTest, ClockDecodificaElDiaYLosMinutos) {
    to_read = {0x8A, 0x00, 0x03, 0x01, 0x2C};  // CLOCK, día 3, 300 minutos desde las 6:00

    const ServerMessage message = protocol.recv_message();

    const auto* clock = std::get_if<ClockDTO>(&message.message);
    ASSERT_NE(clock, nullptr);
    EXPECT_EQ(clock->day, 3);
    EXPECT_EQ(clock->minutes, 300);
}

TEST_F(ClientProtocolTest, SelfStatsDecodificaVidaEnergiaYMonedas) {
    to_read = {0x87,                     // SELF_STATS
               0x00, 0x50,               // vida 80
               0x00, 0x64,               // vida máxima 100
               0x00, 0x1E,               // energía 30
               0x00, 0x46,               // energía máxima 70
               0x00, 0x00, 0x01, 0x00};  // monedas 256 (4 bytes)

    const ServerMessage message = protocol.recv_message();

    const auto* stats = std::get_if<SelfStatsDTO>(&message.message);
    ASSERT_NE(stats, nullptr);
    EXPECT_EQ(stats->actual_health, 80);
    EXPECT_EQ(stats->max_health, 100);
    EXPECT_EQ(stats->actual_energy, 30);
    EXPECT_EQ(stats->max_energy, 70);
    EXPECT_EQ(stats->actual_coins, 256u);
}

TEST_F(ClientProtocolTest, InventoryDecodificaCadaSlot) {
    to_read = {0x88, 0x02,               // INVENTORY, 2 slots
               0x01, 0x00, 0x00, 0x01,   // tipo 1, subtipo 0, calidad 0, cantidad 1
               0x03, 0x02, 0x04, 0x32};  // tipo 3, subtipo 2, calidad 4, cantidad 50

    const ServerMessage message = protocol.recv_message();

    const auto* inventory = std::get_if<InventoryDTO>(&message.message);
    ASSERT_NE(inventory, nullptr);
    ASSERT_EQ(inventory->all_inventory.size(), 2u);

    EXPECT_EQ(inventory->all_inventory[0].info.item_type, 0x01);
    EXPECT_EQ(inventory->all_inventory[0].amount, 1);

    EXPECT_EQ(inventory->all_inventory[1].info.item_type, 0x03);
    EXPECT_EQ(inventory->all_inventory[1].info.subtype, 0x02);
    EXPECT_EQ(inventory->all_inventory[1].info.quality, 0x04);
    EXPECT_EQ(inventory->all_inventory[1].amount, 50);
}

TEST_F(ClientProtocolTest, ZoneInfoDecodificaLasDimensionesYCadaCapa) {
    to_read = {0x81, 0x00, 0x02,         // ZONE_INFO, tipo de zona, subzona 2
               0x00, 0x02, 0x00, 0x02,   // ancho 2, alto 2
               0x02,                     // 2 capas
               0x00,                     // capa 0, cada tile en 4 bytes:
               0x00, 0x00, 0x00, 0x01,   //   id 1
               0x00, 0x00, 0x01, 0x2C,   //   id 300
               0x00, 0x01, 0x11, 0x70,   //   id 70000
               0x00, 0x00, 0x00, 0x01,   //   id 1
               0x01,                     // capa 1
               0x00, 0x00, 0x00, 0x00,   //   id 0 (celda vacía)
               0x00, 0x00, 0x06, 0xDA,   //   id 1754
               0x00, 0x00, 0x00, 0x00,   //   id 0
               0x00, 0x00, 0x00, 0x00};  //  id 0

    const ServerMessage message = protocol.recv_message();

    const auto* zone = std::get_if<ZoneInfoDTO>(&message.message);
    ASSERT_NE(zone, nullptr);
    EXPECT_EQ(zone->subzone, 2);
    EXPECT_EQ(zone->width, 2);
    EXPECT_EQ(zone->height, 2);
    ASSERT_EQ(zone->layers.size(), 2u);

    EXPECT_EQ(static_cast<uint8_t>(zone->layers[0].layer_type), 0x00);
    ASSERT_EQ(zone->layers[0].tiles.size(), 4u);
    EXPECT_EQ(zone->layers[0].tiles[1].id, 300u);
    EXPECT_EQ(zone->layers[0].tiles[2].id, 70000u);  // 0x00011170: usa los 3 bytes bajos

    EXPECT_EQ(static_cast<uint8_t>(zone->layers[1].layer_type), 0x01);
    EXPECT_EQ(zone->layers[1].tiles[1].id, 1754u);
}

TEST_F(ClientProtocolTest, SnapshotConvierteLasPosicionesATiles) {
    to_read = {0x86, 0x00, 0x01,   // SNAPSHOT, 1 entidad
               0x00, 0x07,         // entidad 7
               0x00, 0x50,         // x = 80 / 16 = 5.0
               0x00, 0x28,         // y = 40 / 16 = 2.5
               0x02, 0x01, 0x00};  // dirección, estado, flags

    const ServerMessage message = protocol.recv_message();

    const auto* snapshot = std::get_if<SnapshotDTO>(&message.message);
    ASSERT_NE(snapshot, nullptr);
    ASSERT_EQ(snapshot->entities.size(), 1u);

    const BaseEntityInfo& entity = snapshot->entities[0];
    EXPECT_EQ(entity.entity, 7);
    EXPECT_FLOAT_EQ(entity.x_position, 5.0f);
    EXPECT_FLOAT_EQ(entity.y_position, 2.5f);
    EXPECT_EQ(entity.direction, Direction::DOWN);
    EXPECT_EQ(static_cast<uint8_t>(entity.state), 0x01);
}

// ---- regalos ----

TEST_F(ClientProtocolTest, GiveGiftSeEnviaConSlotCantidadYDestinatario) {
    protocol.send_request(GiveGiftDTO(2, 3, 300));

    // opcode 0x17, slot (1 byte), cantidad (2 bytes), entidad (2 bytes); 300 = 0x012C
    const std::vector<uint8_t> expected = {0x17, 0x02, 0x00, 0x03, 0x01, 0x2C};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, AnswerGiftAceptarSeEnviaConElIdDelRegaloYUno) {
    protocol.send_request(AnswerGiftDTO(7, AnswerType::ACCEPT));

    const std::vector<uint8_t> expected = {0x18, 0x00, 0x07, 0x01};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, AnswerGiftRechazarSeEnviaConElIdDelRegaloYCero) {
    protocol.send_request(AnswerGiftDTO(7, AnswerType::REFUSE));

    const std::vector<uint8_t> expected = {0x18, 0x00, 0x07, 0x00};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, GiftOfferSeDecodificaConRemitenteEItem) {
    // opcode 0x8F, gift_id 7, nombre "Pepe" (2 bytes de largo + texto),
    // ítem: tipo 2 (CROP), subtipo 0, calidad 1, cantidad 3
    to_read = {0x8F, 0x00, 0x07, 0x00, 0x04, 'P', 'e', 'p', 'e', 0x02, 0x00, 0x01, 0x03};

    const ServerMessage message = protocol.recv_message();

    const auto* offer = std::get_if<GiftOfferDTO>(&message.message);
    ASSERT_NE(offer, nullptr);
    EXPECT_EQ(offer->gift_id, 7);
    EXPECT_EQ(offer->from, "Pepe");
    EXPECT_EQ(offer->item.info.item_type, 2);
    EXPECT_EQ(offer->item.info.subtype, 0);
    EXPECT_EQ(offer->item.info.quality, 1);
    EXPECT_EQ(offer->item.amount, 3);
}

TEST_F(ClientProtocolTest, GiftResultSeDecodificaConCadaUnoDeSusResultados) {
    const std::vector<std::pair<uint8_t, GiftResult>> cases = {
            {0x00, GiftResult::ACCEPTED},
            {0x01, GiftResult::REFUSED},
            {0x02, GiftResult::EXPIRED},
    };

    for (const auto& [byte, expected]: cases) {
        to_read = {0x90, 0x00, 0x09, byte};

        const ServerMessage message = protocol.recv_message();

        const auto* result = std::get_if<GiftResultDTO>(&message.message);
        ASSERT_NE(result, nullptr);
        EXPECT_EQ(result->gift_id, 9);
        EXPECT_EQ(result->result, expected);
    }
}

// ---- centro comunitario ----

TEST_F(ClientProtocolTest, DonateItemSeEnviaConSlotYCantidad) {
    protocol.send_request(DonateItemDTO(3, 5));

    const std::vector<uint8_t> expected = {0x1A, 0x03, 0x05};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, DonateCoinsSeEnviaConElMontoEnCuatroBytes) {
    protocol.send_request(DonateCoinsDTO(10000));

    // opcode 0x1B y el monto big-endian; 10000 = 0x00002710
    const std::vector<uint8_t> expected = {0x1B, 0x00, 0x00, 0x27, 0x10};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, CenterStateSeDecodificaConCadaSetYSuEstado) {
    // opcode 0x93, 2 sets: CROP_SET (0x01) completo y FIGHT_SET (0x04) incompleto
    to_read = {0x93, 0x02, 0x01, 0x01, 0x04, 0x00};

    const ServerMessage message = protocol.recv_message();

    const auto* center = std::get_if<CenterStateDTO>(&message.message);
    ASSERT_NE(center, nullptr);
    ASSERT_EQ(center->all_sets.size(), 2u);
    EXPECT_EQ(center->all_sets[0].first, SetType::CROP_SET);
    EXPECT_TRUE(center->all_sets[0].second);
    EXPECT_EQ(center->all_sets[1].first, SetType::FIGHT_SET);
    EXPECT_FALSE(center->all_sets[1].second);
}

TEST_F(ClientProtocolTest, GameCompletedSeDecodificaSoloConSuOpcode) {
    to_read = {0x94};  // GAME_COMPLETED no lleva datos

    const ServerMessage message = protocol.recv_message();

    EXPECT_NE(std::get_if<GameCompletedDTO>(&message.message), nullptr);
}

TEST_F(ClientProtocolTest, CheckCodeSeEnviaConSuOpcodeYElCodigoComoString) {
    to_read = {0x0A};  // respuesta VALID_CODE, que el cliente lee en la misma llamada

    protocol.check_code("AB12");

    // opcode 0x06, tamaño del código (2 bytes big-endian), "AB12" sin nulo final
    const std::vector<uint8_t> expected = {0x06, 0x00, 0x04, 0x41, 0x42, 0x31, 0x32};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, CheckCodeConCodigoExistenteDevuelveValidCode) {
    to_read = {0x0A};

    EXPECT_EQ(protocol.check_code("AB12"), LobbyStatus::VALID_CODE);
}

TEST_F(ClientProtocolTest, CheckCodeConCodigoInexistenteDevuelveInvalidCode) {
    to_read = {0x01};

    EXPECT_EQ(protocol.check_code("ZZZZ"), LobbyStatus::INVALID_CODE);
}

TEST_F(ClientProtocolTest, CheckCodeSiElCanalSeCierraSinRespuestaLanzaSocketClosedError) {
    EXPECT_THROW(protocol.check_code("AB12"), SocketClosedError);
}

TEST_F(ClientProtocolTest, PlayersOnMapDecodificaCantidadIdsNombresZonaYPosiciones) {
    to_read = {0x92, 0x02,                        // PLAYERS_ON_MAP, 2 jugadores
               0x00, 0x07,                        // entidad 7
               0x00, 0x03, 'A',  'n',  'a',       // nombre
               0x03, 0x02,                        // zona 3 (mazmorra), subzona 2
               0x00, 0x50, 0x00, 0x28,            // x = 80 / 16 = 5.0, y = 40 / 16 = 2.5
               0x01, 0x2C,                        // entidad 300 (0x012C)
               0x00, 0x04, 'B',  'e',  't', 'o',  // nombre
               0x00, 0x00,                        // zona 0 (granja), subzona 0
               0x00, 0x18, 0x00, 0x00};           // x = 24 / 16 = 1.5, y = 0.0

    const ServerMessage message = protocol.recv_message();

    const auto* map = std::get_if<PlayersOnMapDTO>(&message.message);
    ASSERT_NE(map, nullptr);
    ASSERT_EQ(map->all_players_on_map.size(), 2u);

    const PlayerOnMap& first = map->all_players_on_map[0];
    EXPECT_EQ(first.entity, 7);
    EXPECT_EQ(first.name, "Ana");
    EXPECT_EQ(static_cast<uint8_t>(first.zone), 0x03);
    EXPECT_EQ(first.subzone, 2);
    EXPECT_FLOAT_EQ(first.x_position, 5.0f);
    EXPECT_FLOAT_EQ(first.y_position, 2.5f);

    const PlayerOnMap& second = map->all_players_on_map[1];
    EXPECT_EQ(second.entity, 300);
    EXPECT_EQ(second.name, "Beto");
    EXPECT_EQ(static_cast<uint8_t>(second.zone), 0x00);
    EXPECT_EQ(second.subzone, 0);
    EXPECT_FLOAT_EQ(second.x_position, 1.5f);
    EXPECT_FLOAT_EQ(second.y_position, 0.0f);
}

TEST_F(ClientProtocolTest, WorldMapDecodificaZonasSubzonasYCapas) {
    to_read = {0x96,                     // WORLD_MAP
               0x01,                     // 1 zona
               0x00,                     // tipo de zona
               0x01,                     // 1 subzona
               0x03,                     // id de la subzona
               0x00, 0x02, 0x00, 0x01,   // ancho 2, alto 1 (el tamaño va por subzona)
               0x01,                     // 1 capa
               0x00,                     // tipo de capa
               0x00, 0x00, 0x01, 0x2C,   // id 300
               0x00, 0x01, 0x11, 0x70};  // id 70000

    const ServerMessage message = protocol.recv_message();

    const auto* world = std::get_if<ServerOp::WorldMapDTO>(&message.message);
    ASSERT_NE(world, nullptr);
    ASSERT_EQ(world->all_zones.size(), 1u);

    const ServerOp::ZoneMap& zone = world->all_zones[0];
    ASSERT_EQ(zone.subzones.size(), 1u);

    const ServerOp::SubzoneMap& subzone = zone.subzones[0];
    EXPECT_EQ(subzone.id, 3);
    EXPECT_EQ(subzone.width, 2);
    EXPECT_EQ(subzone.height, 1);
    ASSERT_EQ(subzone.layers.size(), 1u);
    ASSERT_EQ(subzone.layers[0].tiles.size(), 2u);
    EXPECT_EQ(subzone.layers[0].tiles[0].id, 300u);
    EXPECT_EQ(subzone.layers[0].tiles[1].id, 70000u);
}

TEST_F(ClientProtocolTest, PedirElMapaDelMundoSuscribiendoseEnviaOpcodeYBandera) {
    protocol.send_request(ClientOp::WorldMapDTO(true));

    // opcode 0x1C, subscribe (1 byte): 0x01 = verdadero
    const std::vector<uint8_t> expected = {0x1C, 0x01};
    EXPECT_EQ(written, expected);
}

TEST_F(ClientProtocolTest, PedirElMapaDelMundoSinSuscribirseEnviaLaBanderaEnCero) {
    protocol.send_request(ClientOp::WorldMapDTO(false));

    const std::vector<uint8_t> expected = {0x1C, 0x00};  // subscribe = falso
    EXPECT_EQ(written, expected);
}
