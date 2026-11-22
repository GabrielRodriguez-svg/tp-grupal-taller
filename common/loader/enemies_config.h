#ifndef __ENEMIES_CONFIG_H__
#define __ENEMIES_CONFIG_H__

#include <map>
#include <utility>

#include "../entity/enemy_type.h"

#include "enemy_config.h"


class EnemiesConfig {
private:
    std::map<EnemyType, EnemyConfig> enemies_configuration;

public:
    explicit EnemiesConfig(std::map<EnemyType, EnemyConfig>&& enemies_configuration);

    EnemyConfig get_enemy_config(const EnemyType& type) const;
};

#endif  // __ENEMIES_CONFIG_H__
