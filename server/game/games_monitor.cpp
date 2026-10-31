#include "games_monitor.h"

GamesMonitor::GamesMonitor(const MapCatalog& catalog): catalog(catalog) {
    // to do --> cargar todas las partidas guardadas/creadas anteriormente
    //           mas no hacerle un start();
}

std::optional<GameQueue> GamesMonitor::create_and_join(const PlayerID& p_id,
                                                       ClientQueue client_queue,
                                                       const GameRequirements& req) {
    const auto& map = catalog.get_map(req.map_id);
    auto game = std::make_unique<Game>(req.name, req.max_players, map);
    game->add_player(p_id, client_queue);
    game->start();
    return game->get_game_queue();
}

std::optional<GameQueue> GamesMonitor::join(const PlayerID& p_id, ClientQueue client_queue,
                                            const GameID& g_id) {
    std::lock_guard<std::mutex> lock(mutex);

    auto game = games.find(g_id);
    if (game != games.end()) {
        game->second->add_player(p_id, client_queue);
        return game->second->get_game_queue();
    } else {
        return std::nullopt;
    }
}

InfoGames GamesMonitor::list() const {
    std::lock_guard<std::mutex> lock(mutex);
    InfoGames games_info;

    for (auto& pair: games) {
        auto& game = pair.second;

        auto actual = game->get_active();
        auto max = game->get_max();
        auto name = game->get_name();

        auto info = GameInfo(actual, max, name, game->have_code());
        games_info.push_back(std::move(info));
    }

    return games_info;
}
