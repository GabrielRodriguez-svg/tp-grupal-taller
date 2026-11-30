#include <deque>
#include <memory>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "client/net/client_protocol.h"
#include "server/net/server_protocol.h"

#include "fake_stream.h"

class RoundTripTest: public ::testing::Test {
private:
    static void deliver(std::vector<uint8_t>& from, std::deque<uint8_t>& to) {
        to.insert(to.end(), from.begin(), from.end());
        from.clear();
    }

protected:
    std::vector<uint8_t> client_written;
    std::deque<uint8_t> client_to_read;
    std::vector<uint8_t> server_written;
    std::deque<uint8_t> server_to_read;
    ClientProtocol client;
    ServerProtocol server;

    RoundTripTest():
            client(std::make_unique<FakeStream>(client_written, client_to_read)),
            server(std::make_unique<FakeStream>(server_written, server_to_read)) {}

    void send_to_server() { deliver(client_written, server_to_read); }
    void send_to_client() { deliver(server_written, client_to_read); }
};

// ---- servidor -> cliente ----

TEST_F(RoundTripTest, ZoneStateLlegaIgualAlCliente) {
    server.send_zone_state(ZoneStateDTO(
            std::vector<TileRuntimeInfo>{TileRuntimeInfo{5, 7, ContentType::PLANT, 2, 3, 0x09},
                                         TileRuntimeInfo{256, 2, ContentType::ORE, 1, 0, 0}}));
    send_to_client();

    const ServerMessage message = client.recv_message();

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

TEST_F(RoundTripTest, ZoneInfoLlegaConSusCapas) {
    // Los valores de tipo de zona, de capa y de tile se arman con casts: lo que se prueba es que
    // viajen sin alterarse, no su significado.
    std::vector<LayerInfo> layers;
    layers.push_back(LayerInfo{
            static_cast<LayerType>(0),
            {TileMapInfo{static_cast<TileType>(1)}, TileMapInfo{static_cast<TileType>(3)},
             TileMapInfo{static_cast<TileType>(2)}, TileMapInfo{static_cast<TileType>(1)}}});
    layers.push_back(LayerInfo{
            static_cast<LayerType>(1),
            {TileMapInfo{static_cast<TileType>(0)}, TileMapInfo{static_cast<TileType>(12)},
             TileMapInfo{static_cast<TileType>(0)}, TileMapInfo{static_cast<TileType>(0)}}});
    server.send_zone_info(ZoneInfoDTO(static_cast<ZoneType>(0), 2, 2, 2, std::move(layers)));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* zone = std::get_if<ZoneInfoDTO>(&message.message);
    ASSERT_NE(zone, nullptr);
    EXPECT_EQ(zone->subzone, 2);
    EXPECT_EQ(zone->width, 2);
    EXPECT_EQ(zone->height, 2);
    ASSERT_EQ(zone->layers.size(), 2u);
    ASSERT_EQ(zone->layers[0].tiles.size(), 4u);
    EXPECT_EQ(static_cast<uint8_t>(zone->layers[0].tiles[1].type), 3);
    EXPECT_EQ(static_cast<uint8_t>(zone->layers[1].tiles[1].type), 12);
    EXPECT_EQ(static_cast<uint8_t>(zone->layers[1].layer_type), 1);
}

TEST_F(RoundTripTest, ClockLlegaConDiaYMinutos) {
    server.send_clock(ClockDTO(3, 300));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* clock = std::get_if<ClockDTO>(&message.message);
    ASSERT_NE(clock, nullptr);
    EXPECT_EQ(clock->day, 3);
    EXPECT_EQ(clock->minutes, 300);
}

TEST_F(RoundTripTest, SelfStatsLlegaConTodosSusCampos) {
    server.send_self_stats(SelfStatsDTO(80, 100, 30, 70, 256));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* stats = std::get_if<SelfStatsDTO>(&message.message);
    ASSERT_NE(stats, nullptr);
    EXPECT_EQ(stats->actual_health, 80);
    EXPECT_EQ(stats->max_health, 100);
    EXPECT_EQ(stats->actual_energy, 30);
    EXPECT_EQ(stats->max_energy, 70);
    EXPECT_EQ(stats->actual_coins, 256u);
}

TEST_F(RoundTripTest, EntityRemovedLlegaConEntidadYMotivo) {
    server.send_entity_removed(EntityRemovedDTO{7, EntityRemovedReason::DIED});
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* removed = std::get_if<EntityRemovedDTO>(&message.message);
    ASSERT_NE(removed, nullptr);
    EXPECT_EQ(removed->entity, 7);
    EXPECT_EQ(removed->reason, EntityRemovedReason::DIED);
}

TEST_F(RoundTripTest, SnapshotConservaLasPosicionesEnTiles) {
    std::vector<BaseEntityInfo> entities;
    entities.emplace_back(7, 5.0f, 2.5f, Direction::DOWN, EntityState::HURT, 0);
    server.send_snapshot(SnapshotDTO(std::move(entities)));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* snapshot = std::get_if<SnapshotDTO>(&message.message);
    ASSERT_NE(snapshot, nullptr);
    ASSERT_EQ(snapshot->entities.size(), 1u);
    EXPECT_EQ(snapshot->entities[0].entity, 7);
    EXPECT_FLOAT_EQ(snapshot->entities[0].x_position, 5.0f);
    EXPECT_FLOAT_EQ(snapshot->entities[0].y_position, 2.5f);
    EXPECT_EQ(snapshot->entities[0].direction, Direction::DOWN);
    EXPECT_EQ(snapshot->entities[0].state, EntityState::HURT);
}

// ---- cliente -> servidor ----

TEST_F(RoundTripTest, UseItemLlegaAlServidorIgual) {
    client.send_request(UseItemDTO(2, 5, 7));
    send_to_server();

    ASSERT_TRUE(server.recv_game_operation().has_value());
    const UseItemDTO use = server.recv_use_item_request();

    EXPECT_EQ(use.slot, 2);
    EXPECT_EQ(use.x_tile_position, 5);
    EXPECT_EQ(use.y_tile_position, 7);
}

TEST_F(RoundTripTest, InteractTileLlegaAlServidorIgual) {
    client.send_request(InteractTileDTO(300, 4));
    send_to_server();

    ASSERT_TRUE(server.recv_game_operation().has_value());
    const InteractTileDTO interact = server.recv_interact_tile_request();

    EXPECT_EQ(interact.x_tile_position, 300);
    EXPECT_EQ(interact.y_tile_position, 4);
}

TEST_F(RoundTripTest, InteractEntityLlegaAlServidorIgual) {
    client.send_request(InteractEntityDTO(9));
    send_to_server();

    ASSERT_TRUE(server.recv_game_operation().has_value());
    const InteractEntityDTO interact = server.recv_interact_entity_request();

    EXPECT_EQ(interact.entity, 9);
}

TEST_F(RoundTripTest, PlayersOnMapLlegaConNombresZonasYPosiciones) {
    // El id 300 no entra en un byte: así se detecta si alguna de las dos puntas lo achica.
    std::vector<PlayerOnMap> players;
    players.emplace_back(7, "Ana", ZoneType::DUNGEON, 2, 5.0f, 2.5f);
    players.emplace_back(300, "Beto", ZoneType::FARM, 0, 1.5f, 0.0f);
    server.send_player_on_map(PlayersOnMapDTO(std::move(players)));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* map = std::get_if<PlayersOnMapDTO>(&message.message);
    ASSERT_NE(map, nullptr);
    ASSERT_EQ(map->all_players_on_map.size(), 2u);
    EXPECT_EQ(map->all_players_on_map[0].entity, 7);
    EXPECT_EQ(map->all_players_on_map[0].name, "Ana");
    EXPECT_EQ(map->all_players_on_map[0].zone, ZoneType::DUNGEON);
    EXPECT_EQ(map->all_players_on_map[0].subzone, 2);
    EXPECT_FLOAT_EQ(map->all_players_on_map[0].x_position, 5.0f);
    EXPECT_FLOAT_EQ(map->all_players_on_map[0].y_position, 2.5f);
    EXPECT_EQ(map->all_players_on_map[1].entity, 300);
    EXPECT_EQ(map->all_players_on_map[1].name, "Beto");
    EXPECT_EQ(map->all_players_on_map[1].zone, ZoneType::FARM);
    EXPECT_FLOAT_EQ(map->all_players_on_map[1].x_position, 1.5f);
}

TEST_F(RoundTripTest, PlayersOnMapSinJugadoresLlegaVacio) {
    server.send_player_on_map(PlayersOnMapDTO(std::vector<PlayerOnMap>{}));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* map = std::get_if<PlayersOnMapDTO>(&message.message);
    ASSERT_NE(map, nullptr);
    EXPECT_TRUE(map->all_players_on_map.empty());
}

// ---- regalos ----

TEST_F(RoundTripTest, GiveGiftLlegaAlServidorIgual) {
    client.send_request(GiveGiftDTO(2, 3, 300));
    send_to_server();

    ASSERT_TRUE(server.recv_game_operation().has_value());
    const GiveGiftDTO gift = server.recv_give_gift_request();

    EXPECT_EQ(gift.slot_idx, 2);
    EXPECT_EQ(gift.amount, 3);
    EXPECT_EQ(gift.entity, 300);
}

TEST_F(RoundTripTest, AnswerGiftAceptarLlegaAlServidorIgual) {
    client.send_request(AnswerGiftDTO(7, AnswerType::ACCEPT));
    send_to_server();

    ASSERT_TRUE(server.recv_game_operation().has_value());
    const AnswerGiftDTO answer = server.recv_answer_gift_request();

    EXPECT_EQ(answer.gift_id, 7);
    EXPECT_EQ(answer.answer, AnswerType::ACCEPT);
}

TEST_F(RoundTripTest, AnswerGiftRechazarLlegaAlServidorIgual) {
    client.send_request(AnswerGiftDTO(7, AnswerType::REFUSE));
    send_to_server();

    ASSERT_TRUE(server.recv_game_operation().has_value());
    const AnswerGiftDTO answer = server.recv_answer_gift_request();

    EXPECT_EQ(answer.gift_id, 7);
    EXPECT_EQ(answer.answer, AnswerType::REFUSE);
}

TEST_F(RoundTripTest, GiftOfferLlegaIgualAlCliente) {
    server.send_gift_offer(GiftOfferDTO(7, "Pepe", SlotInfo{ItemInfo{2, 0, 1}, 3}));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* offer = std::get_if<GiftOfferDTO>(&message.message);
    ASSERT_NE(offer, nullptr);
    EXPECT_EQ(offer->gift_id, 7);
    EXPECT_EQ(offer->from, "Pepe");
    EXPECT_EQ(offer->item.info.item_type, 2);
    EXPECT_EQ(offer->item.info.subtype, 0);
    EXPECT_EQ(offer->item.info.quality, 1);
    EXPECT_EQ(offer->item.amount, 3);
}

TEST_F(RoundTripTest, GiftResultLlegaIgualAlCliente) {
    server.send_gift_result(GiftResultDTO(9, GiftResult::EXPIRED));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* result = std::get_if<GiftResultDTO>(&message.message);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->gift_id, 9);
    EXPECT_EQ(result->result, GiftResult::EXPIRED);
}

// ---- centro comunitario ----

TEST_F(RoundTripTest, DonateItemLlegaAlServidorIgual) {
    client.send_request(DonateItemDTO(3, 5));
    send_to_server();

    ASSERT_TRUE(server.recv_game_operation().has_value());
    const DonateItemDTO donation = server.recv_donate_item_request();

    EXPECT_EQ(donation.slot, 3);
    EXPECT_EQ(donation.amount, 5);
}

TEST_F(RoundTripTest, DonateCoinsLlegaAlServidorIgual) {
    client.send_request(DonateCoinsDTO(10000));
    send_to_server();

    ASSERT_TRUE(server.recv_game_operation().has_value());
    const DonateCoinsDTO donation = server.recv_donate_coins_request();

    EXPECT_EQ(donation.amount, 10000u);
}

TEST_F(RoundTripTest, CenterStateLlegaIgualAlCliente) {
    server.send_center_state(CenterStateDTO(std::vector<std::pair<SetType, bool>>{
            {SetType::CROP_SET, true}, {SetType::MONEY_SET, false}}));
    send_to_client();

    const ServerMessage message = client.recv_message();

    const auto* center = std::get_if<CenterStateDTO>(&message.message);
    ASSERT_NE(center, nullptr);
    ASSERT_EQ(center->all_sets.size(), 2u);
    EXPECT_EQ(center->all_sets[0].first, SetType::CROP_SET);
    EXPECT_TRUE(center->all_sets[0].second);
    EXPECT_EQ(center->all_sets[1].first, SetType::MONEY_SET);
    EXPECT_FALSE(center->all_sets[1].second);
}

// ---- lobby ----

TEST_F(RoundTripTest, CheckCodeLlegaAlServidorConElCodigoIntacto) {
    server.send_lobby_status(LobbyStatus::VALID_CODE);
    send_to_client();

    client.check_code("AB12");
    send_to_server();

    const auto operation = server.recv_lobby_operation();
    ASSERT_TRUE(operation.has_value());
    EXPECT_EQ(*operation, LobbyOperation::CHECK_CODE);
    EXPECT_EQ(server.recv_check_code().code, "AB12");
}

TEST_F(RoundTripTest, CheckCodeValidCodeDelServidorLlegaAlCliente) {
    server.send_lobby_status(LobbyStatus::VALID_CODE);
    send_to_client();

    EXPECT_EQ(client.check_code("AB12"), LobbyStatus::VALID_CODE);
}

TEST_F(RoundTripTest, CheckCodeInvalidCodeDelServidorLlegaAlCliente) {
    server.send_lobby_status(LobbyStatus::INVALID_CODE);
    send_to_client();

    EXPECT_EQ(client.check_code("ZZZZ"), LobbyStatus::INVALID_CODE);
}
