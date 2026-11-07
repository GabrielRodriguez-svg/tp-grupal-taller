#include "games_monitor.h"

#include <memory>
#include <mutex>
#include <utility>

#include "map/error/map_not_found_error.h"

#include "appearance.h"
#include "game.h"
#include "game_requirements.h"
#include "game_result.h"
#include "monitor_game_result.h"

GamesMonitor::GamesMonitor(const MapCatalog& catalog): catalog(catalog) {

    result_add_player_translation[AddPlayerResult::OK] = LobbyStatus::SUCCESS;
    result_add_player_translation[AddPlayerResult::NAME_TAKEN] = LobbyStatus::NAME_TAKEN;
    result_add_player_translation[AddPlayerResult::GAME_FULL] = LobbyStatus::GAME_FULL;

    result_reconnect_player_translation[ReconnectPlayerResult::OK] = LobbyStatus::SUCCESS;
    result_reconnect_player_translation[ReconnectPlayerResult::PLAYER_NOT_FOUND] =
            LobbyStatus::PLAYER_NOT_FOUND;
    result_reconnect_player_translation[ReconnectPlayerResult::ALREADY_CONNECTED] =
            LobbyStatus::PLAYER_ALREADY_CONNECTED;
}

GamesMonitor::GamesMonitor(const MapCatalog& catalog, Games&& games):
        catalog(catalog), games(std::move(games)) {

    result_add_player_translation[AddPlayerResult::OK] = LobbyStatus::SUCCESS;
    result_add_player_translation[AddPlayerResult::NAME_TAKEN] = LobbyStatus::NAME_TAKEN;
    result_add_player_translation[AddPlayerResult::GAME_FULL] = LobbyStatus::GAME_FULL;

    result_reconnect_player_translation[ReconnectPlayerResult::OK] = LobbyStatus::SUCCESS;
    result_reconnect_player_translation[ReconnectPlayerResult::PLAYER_NOT_FOUND] =
            LobbyStatus::PLAYER_NOT_FOUND;
    result_reconnect_player_translation[ReconnectPlayerResult::ALREADY_CONNECTED] =
            LobbyStatus::PLAYER_ALREADY_CONNECTED;
}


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
    auto status = is_valid_data_create(req);
    if (status == LobbyStatus::SUCCESS) {

        const auto& map = catalog.get_map(req.map_id);
        auto game = std::make_unique<Game>(req.game_name, MAX_SIZE_GAME, map);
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

    auto status = is_valid_data_join(req);

    if (status == LobbyStatus::SUCCESS) {
        for (const auto& [id, game]: games) {
            if (game->is_multiplayer()) {
                if (req.code == game->get_code().value()) {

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
    InfoGames games_info{};

    for (const auto& [id, game]: games) {
        auto info = GameInfo(id, game->get_name(), game->get_active(), game->get_max(),
                             game->is_multiplayer());
        games_info.push_back(std::move(info));
    }

    return games_info;
}
