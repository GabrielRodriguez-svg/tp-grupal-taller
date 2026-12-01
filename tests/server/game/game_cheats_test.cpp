#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "common/constants.h"
#include "common/entity/animal_type.h"
#include "common/map/content_type.h"
#include "common/map/layer_type.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/client_to_server/kind.h"
#include "common/protocol/game/client_to_server/send_chat.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/self_stats.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/game/server_to_client/tiles_changed.h"
#include "common/protocol/game/server_to_client/welcome.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/seed_type.h"
#include "common/protocol/lobby/appearance_ids.h"
#include "common/protocol/lobby/color.h"
#include "server/game/code_generator.h"
#include "server/game/configuration.h"
#include "server/game/entity/player/appearance.h"
#include "server/game/game.h"
#include "server/game/map/layer.h"
#include "server/game/map/runtime/runtime_map.h"
#include "server/game/map/subzone.h"
#include "server/game/map/tile.h"
#include "server/game/map/zone.h"
#include "server/game/map_catalog.h"
#include "server/game/random_generator.h"

namespace {

constexpr uint16_t FARM_WIDTH = 30;
constexpr uint16_t FARM_HEIGHT = 30;

GameMap make_farm_map() {
    std::map<LayerType, Layer> layers;
    layers.emplace(
            LayerType::LAND,
            Layer(LayerType::LAND, std::vector<Tile>(FARM_WIDTH * FARM_HEIGHT, Tile(1, true))));
    for (const auto layer_type:
         {LayerType::DECORATION_LAND, LayerType::STRUCTURES, LayerType::EXTRA}) {
        layers.emplace(layer_type, Layer(layer_type, std::vector<Tile>(FARM_WIDTH * FARM_HEIGHT,
                                                                       Tile(uint32_t{0}))));
    }

    std::map<SubzoneID, SubZone> subzones;
    subzones.emplace(0, SubZone(0, std::move(layers), {}, FARM_WIDTH, FARM_HEIGHT,
                                std::vector<uint8_t>(FARM_WIDTH * FARM_HEIGHT)));
    std::map<ZoneType, Zone> zones;
    zones.emplace(ZoneType::FARM, Zone(ZoneType::FARM, std::move(subzones)));
    return GameMap(1, "cheat-test", std::move(zones));
}

Configuration make_configuration() {
    return Configuration(
            GameConfig{.game_speed_seconds = 1, .size_per_game = 4},
            PlayerConfig{.initial_health = 100, .initial_energy = 100, .weapon_damage = 10},
            QualityConfig{.base_multiplier = 1.0,
                          .good_multiplier = 1.25,
                          .excellent_multiplier = 2.0,
                          .incredible_multiplier = 4.0,
                          .perfect_multiplier = 8.0},
            TrapConfig{.spikes_damage = 1, .flamethrower_damage = 1},
            PricesConfig({}, {}, {}, {}, {}, {}),
            EnemiesConfig(std::map<EnemyType, EnemyConfig>{}));
}

class GameCheatsTest: public ::testing::Test {
protected:
    RandomGenerator random{42};
    CodeGenerator code_generator;
    Configuration configuration{make_configuration()};
    MapCatalog catalog{std::vector<GameMap>{make_farm_map()}};
    std::unique_ptr<Game> game;
    ClientQueue client_queue = std::make_shared<Queue<ServerMessage>>();

    void SetUp() override {
        auto [static_map, runtime_map] = catalog.get_map(1);
        game = std::make_unique<Game>("cheat-test", "tester", static_map,
                                      RuntimeMap(std::move(runtime_map)), code_generator,
                                      configuration, random);
        const auto appearance =
                Appearance(AccessoryID::None, HatID::None, HairID::None, Color{0, 0, 0},
                           ShirtID::None, PantsID::None, Color{0, 0, 0});
        ASSERT_EQ(game->add_player("tester", client_queue, Appearance(appearance)),
                  AddPlayerResult::OK);
        drain_messages();
    }

    std::vector<ServerMessage> drain_messages() {
        std::vector<ServerMessage> messages;
        ServerMessage message(ServerVariant(WelcomeDTO(0)));
        while (client_queue->try_pop(message)) {
            messages.push_back(std::move(message));
        }
        return messages;
    }

    std::vector<ServerMessage> run_cheat(const std::string& command) {
        game->get_game_queue()->push(
                ClientMessage("tester", SendChatDTO(KindMessage::CHEAT, command)));
        game->tick();
        return drain_messages();
    }

    const SelfStatsDTO* stats_from(const std::vector<ServerMessage>& messages) const {
        for (const auto& message: messages) {
            if (const auto* stats = std::get_if<SelfStatsDTO>(&message.message)) {
                return stats;
            }
        }
        return nullptr;
    }

    const ChatMessageDTO* response_from(const std::vector<ServerMessage>& messages) const {
        for (const auto& message: messages) {
            if (const auto* chat = std::get_if<ChatMessageDTO>(&message.message);
                chat != nullptr && chat->kind == KindMessage::SYSTEM && chat->sender == "CHEAT") {
                return chat;
            }
        }
        return nullptr;
    }
};

TEST_F(GameCheatsTest, LifeAndEnergyCheatsSetAndRestoreCurrentValues) {
    auto messages = run_cheat("/vida 25");
    ASSERT_NE(stats_from(messages), nullptr);
    EXPECT_EQ(stats_from(messages)->actual_health, 25u);
    ASSERT_NE(response_from(messages), nullptr);

    messages = run_cheat("/energia 35");
    ASSERT_NE(stats_from(messages), nullptr);
    EXPECT_EQ(stats_from(messages)->actual_energy, 35u);

    messages = run_cheat("/mas_vida 25");
    ASSERT_NE(stats_from(messages), nullptr);
    EXPECT_EQ(stats_from(messages)->max_health, 125u);
    EXPECT_EQ(stats_from(messages)->actual_health, 50u);

    messages = run_cheat("/mas_energia 15");
    ASSERT_NE(stats_from(messages), nullptr);
    EXPECT_EQ(stats_from(messages)->max_energy, 115u);
    EXPECT_EQ(stats_from(messages)->actual_energy, 50u);

    messages = run_cheat("/curar");
    ASSERT_NE(stats_from(messages), nullptr);
    EXPECT_EQ(stats_from(messages)->actual_health, stats_from(messages)->max_health);

    messages = run_cheat("/energia");
    ASSERT_NE(stats_from(messages), nullptr);
    EXPECT_EQ(stats_from(messages)->actual_energy, stats_from(messages)->max_energy);
}

TEST_F(GameCheatsTest, MoneyCheatUpdatesPlayerStats) {
    const auto messages = run_cheat("/monedas 500");
    const auto* stats = stats_from(messages);
    ASSERT_NE(stats, nullptr);
    EXPECT_GE(stats->actual_coins, 500u);
    ASSERT_NE(response_from(messages), nullptr);
    EXPECT_EQ(response_from(messages)->kind, KindMessage::SYSTEM);
}

TEST_F(GameCheatsTest, ItemCheatAddsCropsAndSeedsToInventory) {
    auto messages = run_cheat("/item crop pumpkin 3");
    const auto crop_inventory =
            std::find_if(messages.begin(), messages.end(), [](const ServerMessage& message) {
                return std::holds_alternative<InventoryDTO>(message.message);
            });
    ASSERT_NE(crop_inventory, messages.end());
    const auto& crops = std::get<InventoryDTO>(crop_inventory->message).all_inventory;
    EXPECT_TRUE(std::any_of(crops.begin(), crops.end(), [](const SlotInfo& slot) {
        return slot.info.item_type == static_cast<uint8_t>(ItemType::CROP) &&
               slot.info.subtype == static_cast<uint8_t>(CropType::PUMPKIN) && slot.amount == 3;
    }));

    messages = run_cheat("/item semilla potato 2");
    const auto seed_inventory =
            std::find_if(messages.begin(), messages.end(), [](const ServerMessage& message) {
                return std::holds_alternative<InventoryDTO>(message.message);
            });
    ASSERT_NE(seed_inventory, messages.end());
    const auto& seeds = std::get<InventoryDTO>(seed_inventory->message).all_inventory;
    EXPECT_TRUE(std::any_of(seeds.begin(), seeds.end(), [](const SlotInfo& slot) {
        return slot.info.item_type == static_cast<uint8_t>(ItemType::SEED) &&
               slot.info.subtype == static_cast<uint8_t>(SeedType::POTATO) && slot.amount == 2;
    }));
}

TEST_F(GameCheatsTest, PlantCheatCreatesCropOnFarmLand) {
    const auto messages = run_cheat("/plantar pumpkin 3 4");
    ASSERT_NE(response_from(messages), nullptr);
    EXPECT_NE(response_from(messages)->text.find("Planta agregada"), std::string::npos);

    EXPECT_TRUE(std::any_of(messages.begin(), messages.end(), [](const ServerMessage& message) {
        const auto* changed = std::get_if<TilesChangedDTO>(&message.message);
        return changed != nullptr &&
               std::any_of(changed->all_tiles_changed.begin(), changed->all_tiles_changed.end(),
                           [](const TileRuntimeInfo& tile) {
                               return tile.x_tile_position == 3 && tile.y_tile_position == 4 &&
                                      tile.type == ContentType::PLANT &&
                                      tile.sub_type == static_cast<uint8_t>(CropType::PUMPKIN);
                           });
    }));
}

TEST_F(GameCheatsTest, InvalidCheatReturnsPrivateHelpResponse) {
    const auto messages = run_cheat("/item crop not_a_crop");
    ASSERT_NE(response_from(messages), nullptr);
    EXPECT_NE(response_from(messages)->text.find("/ayuda"), std::string::npos);
}

}  // namespace
