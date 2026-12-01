#ifndef __GAMES_MONITOR_H__
#define __GAMES_MONITOR_H__

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../../common/constants.h"
#include "../../common/loader/toml_loader.h"
#include "../../common/protocol/game/game_info.h"
#include "../../common/protocol/lobby/lobby_protocol.h"
#include "../../common/queue.h"
#include "../commands/command.h"
#include "entity/player/appearance.h"
#include "server/game/persistence/save_store.h"
#include "server/game/random_generator.h"

#include "code_generator.h"
#include "configuration.h"
#include "game.h"
#include "game_requirements.h"
#include "game_result.h"
#include "map_catalog.h"
#include "monitor_game_result.h"

using Games = std::map<GameID, std::unique_ptr<Game>>;
using ClientQueue = std::shared_ptr<Queue<ServerMessage>>;
using InfoGames = std::vector<GameInfo>;

class GamesMonitor {
private:
    std::map<AddPlayerResult, LobbyStatus> result_add_player_translation;
    std::map<ReconnectPlayerResult, LobbyStatus> result_reconnect_player_translation;


    RandomGenerator generator;
    CodeGenerator code_generator;
    std::unordered_set<std::string> used_codes;


    const MapCatalog& catalog;
    Configuration configuration;

    SaveStore save_store{std::filesystem::path("saves")};
    mutable std::mutex mutex;
    mutable Games games;
    GameID next_game_id = 1;

    void reap_failed_games() const;

    bool is_valid_appearance(const Appearance& appear) const;

    LobbyStatus is_valid_data_create(const CreateRequirements& req) const;

    LobbyStatus is_valid_data_join(const JoinRequirements& req) const;

    void load_saved_games();

public:
    explicit GamesMonitor(const MapCatalog& catalog, Games&& games,
                          CodeGenerator&& code_generator);  // ya hay juegos

    explicit GamesMonitor(const MapCatalog& catalog,
                          TomlLoader& toml_loader);  // si no hay juegos que cargar

    GameResult create_and_join(ClientQueue client_queue, CreateRequirements& req);

    GameResult join(ClientQueue client_queue, JoinRequirements& req);

    GameResult resume(ClientQueue client_queue, const ResumeRequirements& req);

    InfoGames list() const;

    bool check_code(const std::string& code);
};

#endif  // __GAMES_MONITOR_H__
