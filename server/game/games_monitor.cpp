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
    // to do --> cargar todas las partidas guardadas/creadas anteriormente
    //           mas no hacerle un start();
}


bool GamesMonitor::is_valid_appearance(const Appearance& appear) const {
    if (appear.get_pants() == PantsID::None || appear.get_shirt() == ShirtID::None) {
        return false;
    }
    return true;
}

LobbyStatus GamesMonitor::translate_join_result(const AddPlayerResult& res) const {
    if (res == AddPlayerResult::OK) {
        return LobbyStatus::SUCCESS;
    } else if (res == AddPlayerResult::NAME_TAKEN) {
        return LobbyStatus::NAME_TAKEN;
    } else {
        return LobbyStatus::GAME_FULL;
    }
}

LobbyStatus GamesMonitor::translate_resume_result(const ReconnectPlayerResult& res) const {
    if (res == ReconnectPlayerResult::OK) {
        return LobbyStatus::SUCCESS;
    } else if (res == ReconnectPlayerResult::PLAYER_NOT_FOUND) {
        return LobbyStatus::PLAYER_NOT_FOUND;
    }
    return LobbyStatus::PLAYER_ALREADY_CONNECTED;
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

LobbyStatus GamesMonitor::is_valid_data_resume(const ResumeRequirements& req) const {
    // luego ver si hace falta éste función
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

                    auto res_translated = translate_join_result(game->add_player(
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

    // auto status = is_valid_data_resume(req);
    // if (status == LobbyStatus::SUCCESS) {

    // }
    // return GameResult{.status = status};
    const auto& iter = games.find(req.game_id);
    if (iter != games.end()) {
        auto& game = iter->second;
        auto res_translated =
                translate_resume_result(game->reconnect_player(req.character_name, client_queue));

        if (res_translated != LobbyStatus::SUCCESS) {
            return GameResult{.status = res_translated};
        }
        return GameResult{.status = res_translated, .game_queue = game->get_game_queue()};
    }
    return GameResult{.status = LobbyStatus::GAME_NOT_FOUND};
}

InfoGames GamesMonitor::list() const {
    std::lock_guard<std::mutex> lock(mutex);
    InfoGames games_info;

    for (const auto& [id, game]: games) {
        auto info = GameInfo(id, game->get_name(), game->get_active(), game->get_max(),
                             game->is_multiplayer());
        games_info.push_back(std::move(info));
    }

    return games_info;
}
