#ifndef SERVER_GAME_DUNGEON_RULES_H
#define SERVER_GAME_DUNGEON_RULES_H

#include <cstdint>

#include "common/constants.h"
#include "common/protocol/inventory/ore_type.h"
#include "server/game/random_generator.h"

struct DungeonRules {
    uint8_t level_count = DUNGEON_LEVEL_COUNT;
    uint8_t first_gold_level = DUNGEON_FIRST_GOLD_LEVEL;
    uint8_t ore_nodes_per_level = DUNGEON_ORE_NODES_PER_LEVEL;
    uint8_t abandoned_chests_per_level = DUNGEON_ABANDONED_CHESTS_PER_LEVEL;
    uint8_t orc_group_min = ORC_GROUP_MIN;
    uint8_t orc_group_max = ORC_GROUP_MAX;
    double enemy_gold_drop_chance = DUNGEON_ENEMY_GOLD_DROP_CHANCE;
    double orc_silver_drop_chance = ORC_SILVER_DROP_CHANCE;
    double lapis_break_chance = DUNGEON_LAPIS_BREAK_CHANCE;
    double silver_orc_horde_chance = DUNGEON_SILVER_ORC_HORDE_CHANCE;
    double coal_spawn_weight = DUNGEON_COAL_SPAWN_WEIGHT;
    double lapis_spawn_weight = DUNGEON_LAPIS_SPAWN_WEIGHT;
    double silver_spawn_weight = DUNGEON_SILVER_SPAWN_WEIGHT;
    double gold_spawn_weight = DUNGEON_GOLD_SPAWN_WEIGHT;

    OreType roll_ore(uint8_t level, RandomGenerator& generator) const {
        const auto gold_weight = level >= first_gold_level ? gold_spawn_weight : 0.0;
        auto roll = generator.get_random_real(
                0.0, coal_spawn_weight + lapis_spawn_weight + silver_spawn_weight + gold_weight);
        if (roll < coal_spawn_weight) {
            return OreType::COAL;
        }
        roll -= coal_spawn_weight;
        if (roll < lapis_spawn_weight) {
            return OreType::LAPIS_LAZULI;
        }
        roll -= lapis_spawn_weight;
        if (roll < silver_spawn_weight) {
            return OreType::SILVER;
        }
        return OreType::GOLD;
    }

    bool ore_breaks(OreType type, RandomGenerator& generator) const {
        return type == OreType::LAPIS_LAZULI && generator.get_random_bool(lapis_break_chance);
    }

    uint8_t mining_hits(OreType type) const {
        switch (type) {
            case OreType::COAL:
                return DUNGEON_COAL_MINING_HITS;
            case OreType::LAPIS_LAZULI:
                return DUNGEON_LAPIS_MINING_HITS;
            case OreType::SILVER:
                return DUNGEON_SILVER_MINING_HITS;
            case OreType::GOLD:
                return DUNGEON_GOLD_MINING_HITS;
        }
        return DUNGEON_COAL_MINING_HITS;
    }

    bool silver_attracts_orcs(OreType type, RandomGenerator& generator) const {
        return type == OreType::SILVER && generator.get_random_bool(silver_orc_horde_chance);
    }
};

#endif  // SERVER_GAME_DUNGEON_RULES_H
