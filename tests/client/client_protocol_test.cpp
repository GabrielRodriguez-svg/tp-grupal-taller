#include "net/client_protocol.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <sys/socket.h>

#include "common/socket.h"
#include "common/socket_closed_error.h"

namespace {
constexpr const char* HOST = "127.0.0.1";
constexpr const char* PORT = "54321";
}  // namespace

class ClientProtocolTest: public ::testing::Test {
protected:
    std::unique_ptr<ClientProtocol> protocol;
    std::unique_ptr<Socket> server_skt;

    void SetUp() override {
        Socket listener(PORT);
        Socket client_skt(HOST, PORT);
        server_skt = std::make_unique<Socket>(listener.accept());
        protocol = std::make_unique<ClientProtocol>(std::move(client_skt));
    }

    void server_sends(const std::vector<uint8_t>& bytes) {
        server_skt->sendall(bytes.data(), static_cast<unsigned int>(bytes.size()));
    }

    std::vector<uint8_t> server_receives(unsigned int size) {
        std::vector<uint8_t> bytes(size);
        server_skt->recvall(bytes.data(), size);
        return bytes;
    }
};

TEST_F(ClientProtocolTest, JoinGameSendsRequestAndReturnsGameId) {
    server_sends({0x00, 0x00, 0x05});  // SUCCESS, game_id = 5

    const JoinRequestDTO request(
            "1234", "Pepito",
            AppearanceDTO(HairID{1}, AccessoryID{0}, HatID{0}, PantsID{3}, ShirtID{4}));

    GameID game_id = 0;
    const LobbyStatus status = protocol->join_game(request, game_id);

    EXPECT_EQ(status, LobbyStatus::SUCCESS);
    EXPECT_EQ(game_id, 5);

    const std::vector<uint8_t> expected = {
            0x01,                                        // <Operation>
            0x00, 0x04, '1',  '2',  '3', '4',            // <size_code><game_code>
            0x00, 0x06, 'P',  'e',  'p', 'i', 't', 'o',  // <size_name><character_name>
            0x01, 0x00, 0x00, 0x03, 0x04};               // <Appearance>

    EXPECT_EQ(server_receives(static_cast<unsigned int>(expected.size())), expected);
}

TEST_F(ClientProtocolTest, JoinGameWithInvalidCodeReturnsStatusOnly) {
    server_sends({0x01});  // INVALID_CODE

    const JoinRequestDTO request(
            "9999", "Pepito",
            AppearanceDTO(HairID{1}, AccessoryID{0}, HatID{0}, PantsID{3}, ShirtID{4}));

    GameID game_id = 0;
    const LobbyStatus status = protocol->join_game(request, game_id);

    EXPECT_EQ(status, LobbyStatus::INVALID_CODE);
    EXPECT_EQ(game_id, 0);
}

TEST_F(ClientProtocolTest, ResumeGameSendsGameIdAndCharacterName) {
    server_sends({0x00});  // SUCCESS

    const ResumeRequestDTO request(5, "Pepito");

    const LobbyStatus status = protocol->resume_game(request);

    EXPECT_EQ(status, LobbyStatus::SUCCESS);

    const std::vector<uint8_t> expected = {0x02,        // <Operation>
                                           0x00, 0x05,  // <game_id>
                                           0x00, 0x06, 'P', 'e',
                                           'p',  'i',  't', 'o'};  // <size_name><character_name>

    EXPECT_EQ(server_receives(static_cast<unsigned int>(expected.size())), expected);
}


TEST_F(ClientProtocolTest, ResumeGameWithUnknownGameReturnsGameNotFound) {
    server_sends({0x04});  // GAME_NOT_FOUND

    const ResumeRequestDTO request(99, "Pepito");

    const LobbyStatus status = protocol->resume_game(request);

    EXPECT_EQ(status, LobbyStatus::GAME_NOT_FOUND);
}

TEST_F(ClientProtocolTest, ListGamesSendsOpcodeAndDecodesGames) {
    server_sends({0x00, 0x01,                      // count = 1
                  0x00, 0x03,                      // game_id = 3
                  0x00, 0x04, 'a', 'b', 'c', 'd',  // nombre
                  0x01,                            // multijugador
                  0x02, 0x04});                    // 2 jugadores de 4

    const std::vector<GameInfo> games = protocol->list_games();

    ASSERT_EQ(games.size(), 1U);
    EXPECT_EQ(games[0].id, 3);
    EXPECT_EQ(games[0].name, "abcd");
    EXPECT_TRUE(games[0].multiplayer);
    EXPECT_EQ(games[0].players, 2);
    EXPECT_EQ(games[0].max_players, 4);
    EXPECT_EQ(server_receives(1), std::vector<uint8_t>({0x03}));
}

TEST_F(ClientProtocolTest, ListMapsWithNoMapsReturnsEmptyList) {
    server_sends({0x00, 0x00});  // count = 0

    EXPECT_TRUE(protocol->list_maps().empty());
    EXPECT_EQ(server_receives(1), std::vector<uint8_t>({0x04}));
}

TEST_F(ClientProtocolTest, ListMapsSendsOpcodeAndDecodesMaps) {
    server_sends({0x00, 0x02,                                        // count = 2
                  0x01, 0x00, 0x06, 'G', 'r', 'a', 'n', 'j', 'a',    // id 1, "Granja"
                  0x02, 0x00, 0x06, 'B', 'o', 's', 'q', 'u', 'e'});  // id 2, "Bosque"

    const std::vector<MapInfo> maps = protocol->list_maps();

    ASSERT_EQ(maps.size(), 2U);
    EXPECT_EQ(maps[0].id, 1);
    EXPECT_EQ(maps[0].name, "Granja");
    EXPECT_EQ(maps[1].id, 2);
    EXPECT_EQ(maps[1].name, "Bosque");
    EXPECT_EQ(server_receives(1), std::vector<uint8_t>({0x04}));
}

TEST_F(ClientProtocolTest, CreateGameSendsRequestAndReturnsGameId) {
    server_sends({0x00, 0x00, 0x07});  // SUCCESS, game_id = 7

    const CreateRequestDTO request(
            "Granja", "Pepito", MapID(2),
            AppearanceDTO(HairID{1}, AccessoryID{0}, HatID{0}, PantsID{3}, ShirtID{4}));
    GameID game_id = 0;
    const LobbyStatus status = protocol->create_game(request, game_id);

    EXPECT_EQ(status, LobbyStatus::SUCCESS);
    EXPECT_EQ(game_id, 7);

    const std::vector<uint8_t> expected = {
            0x05,                                        // <Operation>
            0x00, 0x06, 'G',  'r',  'a', 'n', 'j', 'a',  // <size_game_name><game_name>
            0x00, 0x06, 'P',  'e',  'p', 'i', 't', 'o',  // <size_char_name><character_name>
            0x02,                                        // <map_id>
            0x01, 0x00, 0x00, 0x03, 0x04};               // <Appearance>
    EXPECT_EQ(server_receives(static_cast<unsigned int>(expected.size())), expected);
}

TEST_F(ClientProtocolTest, CreateGameWithErrorStatusDoesNotReadGameId) {
    server_sends({0x07});  // MAP_NOT_FOUND

    const CreateRequestDTO request(
            "Granja", "Pepito", MapID(9),
            AppearanceDTO(HairID{0}, AccessoryID{0}, HatID{0}, PantsID{1}, ShirtID{1}));
    GameID game_id = 0;

    EXPECT_EQ(protocol->create_game(request, game_id), LobbyStatus::MAP_NOT_FOUND);
    EXPECT_EQ(game_id, 0);
}

TEST_F(ClientProtocolTest, ThrowsWhenServerClosesTheConnection) {
    server_skt->shutdown(SHUT_WR);  // el servidor deja de enviar: el cliente lee fin de stream

    EXPECT_THROW(protocol->list_maps(), SocketClosedError);
}
