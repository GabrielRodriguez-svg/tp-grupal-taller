#ifndef __CONFIGURATION_H__
#define __CONFIGURATION_H__

#include <utility>

#include "../../common/loader/toml_loader.h"

struct Configuration {
    GameConfig game_config;
    PlayerConfig player_config;
    QualityConfig quality_config;
    TrapConfig trap_config;
    PricesConfig prices_config;
    EnemiesConfig enemies_config;

    Configuration(GameConfig&& game_config, PlayerConfig&& player_config,
                  QualityConfig&& quality_config, TrapConfig&& trap_config,
                  PricesConfig&& prices_config, EnemiesConfig&& enemies_config):
            game_config(std::move(game_config)),
            player_config(std::move(player_config)),
            quality_config(std::move(quality_config)),
            trap_config(std::move(trap_config)),
            prices_config(std::move(prices_config)),
            enemies_config(std::move(enemies_config)) {}
};

#endif  // __CONFIGURATION_H__
