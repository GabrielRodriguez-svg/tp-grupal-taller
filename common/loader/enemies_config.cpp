#include "enemies_config.h"

EnemiesConfig::EnemiesConfig(std::map<EnemyType, EnemyConfig>&& enemies_configuration):
        enemies_configuration(std::move(enemies_configuration)) {}

EnemyConfig EnemiesConfig::get_enemy_config(const EnemyType& type) const {
    return enemies_configuration.at(type);
}
