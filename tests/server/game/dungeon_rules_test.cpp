#include "server/game/dungeon_rules.h"

#include <cstdint>

#include <gtest/gtest.h>

#include "common/protocol/inventory/ore_type.h"
#include "server/game/random_generator.h"

TEST(DungeonRulesTest, GoldOreOnlyAppearsStartingAtLevelFive) {
    DungeonRules rules;
    RandomGenerator generator(42);

    for (uint8_t level = 1; level < rules.first_gold_level; ++level) {
        for (int attempt = 0; attempt < 1000; ++attempt) {
            EXPECT_NE(rules.roll_ore(level, generator), OreType::GOLD);
        }
    }

    uint32_t gold_nodes = 0;
    for (int attempt = 0; attempt < 10000; ++attempt) {
        gold_nodes += rules.roll_ore(rules.first_gold_level, generator) == OreType::GOLD;
    }
    EXPECT_GT(gold_nodes, 0);
    EXPECT_LT(gold_nodes, 1000);
}

TEST(DungeonRulesTest, RareMiningOutcomesUseConfiguredProbabilities) {
    DungeonRules rules;
    RandomGenerator generator(1234);
    uint32_t broken_lapis = 0;
    uint32_t silver_hordes = 0;
    constexpr uint32_t rolls = 20000;

    for (uint32_t attempt = 0; attempt < rolls; ++attempt) {
        broken_lapis += rules.ore_breaks(OreType::LAPIS_LAZULI, generator);
        silver_hordes += rules.silver_attracts_orcs(OreType::SILVER, generator);
    }

    EXPECT_NEAR(static_cast<double>(broken_lapis) / rolls, rules.lapis_break_chance, 0.02);
    EXPECT_NEAR(static_cast<double>(silver_hordes) / rolls, rules.silver_orc_horde_chance, 0.02);
}
