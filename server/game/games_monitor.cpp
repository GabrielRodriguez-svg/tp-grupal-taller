#include "games_monitor.h"

#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <iostream>
#include <algorithm>
#include <exception>

#include "common/loader/toml_loader.h"
#include "common/protocol/lobby/appearance_ids.h"
#include "common/protocol/lobby/lobby_protocol.h"
#include "server/game/entity/player/appearance.h"
#include "server/game/game.h"
#include "server/game/game_requirements.h"
#include "server/game/game_result.h"
#include "server/game/map/error/map_not_found_error.h"
#include "server/game/map_catalog.h"
#include "server/game/monitor_game_result.h"

GamesMonitor::GamesMonitor(const MapCatalog& catalog, TomlLoader& toml_loader):
        catalog(catalog),
        configuration(toml_loader.get_game_config(), toml_loader.get_player_config(),
                      toml_loader.get_quality_config(), toml_loader.get_traps_config(),
                      toml_loader.get_table_prices(), toml_loader.get_enemies_config()) {

    result_add_player_translation[AddPlayerResult::OK] = LobbyStatus::SUCCESS;
    result_add_player_translation[AddPlayerResult::NAME_TAKEN] = LobbyStatus::NAME_TAKEN;
    result_add_player_translation[AddPlayerResult::GAME_FULL] = LobbyStatus::GAME_FULL;

    result_reconnect_player_translation[ReconnectPlayerResult::OK] = LobbyStatus::SUCCESS;
    result_reconnect_player_translation[ReconnectPlayerResult::PLAYER_NOT_FOUND] =
            LobbyStatus::PLAYER_NOT_FOUND;
    result_reconnect_player_translation[ReconnectPlayerResult::ALREADY_CONNECTED] =
            LobbyStatus::PLAYER_ALREADY_CONNECTED;
    load_saved_games();
}

void GamesMonitor::reap_failed_games() const {
    for (auto game = games.begin(); game != games.end();) {
        if (game->second->has_failed()) {
            // Game destruction joins its worker before releasing the game state.
            game = games.erase(game);
        } else {
            ++game;
        }
    }
}


// GamesMonitor::GamesMonitor(
//     const MapCatalog& catalog,
//     Games&& games_,
//     CodeGenerator&& code_generator
// ):  code_generator(std::move(code_generator)), catalog(catalog), games(std::move(games_)) {

//     result_add_player_translation[AddPlayerResult::OK] = LobbyStatus::SUCCESS;
//     result_add_player_translation[AddPlayerResult::NAME_TAKEN] = LobbyStatus::NAME_TAKEN;
//     result_add_player_translation[AddPlayerResult::GAME_FULL] = LobbyStatus::GAME_FULL;

//     result_reconnect_player_translation[ReconnectPlayerResult::OK] = LobbyStatus::SUCCESS;
//     result_reconnect_player_translation[ReconnectPlayerResult::PLAYER_NOT_FOUND] =
//             LobbyStatus::PLAYER_NOT_FOUND;
//     result_reconnect_player_translation[ReconnectPlayerResult::ALREADY_CONNECTED] =
//             LobbyStatus::PLAYER_ALREADY_CONNECTED;

// }


bool GamesMonitor::is_valid_appearance(const Appearance& appear) const {
    if (appear.get_pants() == PantsID::None || appear.get_shirt() == ShirtID::None) {
        return false;
    }
    return true;
}

LobbyStatus GamesMonitor::is_valid_data_create(const CreateRequirements& req) const {
    try {
        catalog.get_map(req.map_id);

        if (!is_valid_appearance(req.appearance)) {
            return LobbyStatus::INVALID_DATA;
        }

        return LobbyStatus::SUCCESS;

    } catch (const MapNotFound&) {
        return LobbyStatus::MAP_NOT_FOUND;
    }
}

LobbyStatus GamesMonitor::is_valid_data_join(const JoinRequirements& req) const {
    if (!is_valid_appearance(req.appearance)) {
        return LobbyStatus::INVALID_DATA;
    }
    return LobbyStatus::SUCCESS;
}

GameResult GamesMonitor::create_and_join(ClientQueue client_queue, CreateRequirements& req) {
    std::lock_guard<std::mutex> lock(mutex);
    reap_failed_games();

    auto status = is_valid_data_create(req);
    if (status == LobbyStatus::SUCCESS) {

        auto [map, run] = catalog.get_map(req.map_id);
        auto game = std::make_unique<Game>(req.game_name, req.character_name, map, std::move(run),
        code_generator, configuration, generator);
        game->set_save_callback([&store = save_store, id = next_game_id](const SavedGame& saved) {
            store.save(id, saved);
        });
        game->add_player(req.character_name, client_queue, std::move(req.appearance));

        auto game_res = GameResult{
                .status = status, .game_id = next_game_id, .game_queue = game->get_game_queue()};

        games.try_emplace(next_game_id, std::move(game));
        games.at(next_game_id)->start();

        next_game_id++;
        return game_res;
    } else {
        return GameResult{.status = status};
    }
}

GameResult GamesMonitor::join(ClientQueue client_queue, JoinRequirements& req) {
    std::lock_guard<std::mutex> lock(mutex);
    reap_failed_games();

    auto status = is_valid_data_join(req);

    if (status == LobbyStatus::SUCCESS) {
        for (const auto& [id, game]: games) {
            if (game->has_code()) {
                if (req.code == game->get_code()) {

                    const auto res_translated = result_add_player_translation.at(game->add_player(
                            req.character_name, client_queue, std::move(req.appearance)));

                    if (res_translated == LobbyStatus::SUCCESS) {
                        return GameResult{.status = res_translated,
                                          .game_id = id,
                                          .game_queue = game->get_game_queue()};
                    }

                    return GameResult{.status = res_translated};
                }
            }
        }
        return GameResult{.status = LobbyStatus::INVALID_CODE};
    } else {
        return GameResult{.status = status};
    }
}

GameResult GamesMonitor::resume(ClientQueue client_queue, const ResumeRequirements& req) {
    std::lock_guard<std::mutex> lock(mutex);
    reap_failed_games();

    const auto& iter = games.find(req.game_id);
    if (iter != games.end()) {
        auto& game = iter->second;
        const auto res_translated = result_reconnect_player_translation.at(
                game->reconnect_player(req.character_name, client_queue));

        if (res_translated != LobbyStatus::SUCCESS) {
            return GameResult{.status = res_translated};
        }
        return GameResult{.status = res_translated, .game_queue = game->get_game_queue()};
    }
    return GameResult{.status = LobbyStatus::GAME_NOT_FOUND};
}

InfoGames GamesMonitor::list() const {
    std::lock_guard<std::mutex> lock(mutex);
    reap_failed_games();
    InfoGames games_info{};

    for (const auto& [id, game]: games) {
        auto info = GameInfo(id, game->get_name(), game->has_code(), game->get_joined_players(),
                             game->get_max());
        games_info.push_back(std::move(info));
    }

    return games_info;
}

bool GamesMonitor::check_code(const std::string& code) {
    std::lock_guard<std::mutex> lock(mutex);
    reap_failed_games();

    if (!code_generator.is_valid(code)) {
        return false;
    }

    for (const auto& [id, game]: games) {
        if (game->has_code()) {
            if (game->get_code() == code) {
                return true;
            }
        }
    }

    // ningún juego tiene ese codigo
    return false;
}

void GamesMonitor::load_saved_games() {
    for (const auto& [id, saved]: save_store.load_all()) {
        try {
            auto [map, run] = catalog.get_map(static_cast<MapID>(saved.map_id));
            auto game = std::make_unique<Game>(saved.name, saved.creator, map, std::move(run),
                                               code_generator, configuration, generator);
            game->restore(saved);
            game->set_save_callback([&store = save_store, id](const SavedGame& to_save) {
                store.save(id, to_save);
            });
            game->start();
            games.try_emplace(id, std::move(game));
            next_game_id = std::max<GameID>(next_game_id, id + 1);
        } catch (const std::exception& error) {
            
            std::cerr << "no se pudo cargar la partida " << id << ": " << error.what()
                      << std::endl;
        }
    }
}
