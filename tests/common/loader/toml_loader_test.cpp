#include "../../../common/loader/toml_loader.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <unistd.h>

#include "../../../common/constants.h"
#include "../../../common/loader/loader_constants.h"
#include "common/entity/animal_type.h"
#include "common/entity/enemy_type.h"
#include "common/loader/price_config.h"
#include "common/printer.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/decoration_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "common/protocol/inventory/product_type.h"
#include "common/protocol/inventory/seed_type.h"

namespace {

namespace fs = std::filesystem;

uint16_t value_of(const PriceConfig& price) { return price.price; }

std::string section(std::string_view name) { return "[" + std::string(name) + "]\n"; }

std::string section(std::string_view parent, std::string_view child) {
    return "[" + std::string(parent) + "." + std::string(child) + "]\n";
}

template <typename Value>
std::string entry(std::string_view key, const Value& value) {
    std::ostringstream out;
    out << key << " = " << value << "\n";
    return out.str();
}

std::string text(std::string_view value) { return "\"" + std::string(value) + "\""; }

// Una duración de día que NO cumple (ticks por día) % (minutos del día) == 0
uint32_t invalid_day_seconds() {
    uint32_t seconds = 1;
    while ((TICKS_PER_SECOND * seconds) % DAY_LENGTH_MINUTES == 0) {
        ++seconds;
    }
    return seconds;
}

// 1200 s es una duración válida con tick rates que sean múltiplos de 10
constexpr uint32_t VALID_DAY_SECONDS = 1200;
static_assert((TICKS_PER_SECOND * VALID_DAY_SECONDS) % DAY_LENGTH_MINUTES == 0,
              "VALID_DAY_SECONDS tiene que ser una duración válida para TICKS_PER_SECOND");

class TomlLoaderTest: public ::testing::Test {
protected:
    fs::path dir;
    Printer printer;

    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        dir = fs::temp_directory_path() /
              ("toml_loader_test_" + std::to_string(::getpid()) + "_" + info->name());
        fs::remove_all(dir);
        fs::create_directories(dir);
    }

    void TearDown() override { fs::remove_all(dir); }

    fs::path write(const std::string& content, const std::string& name = "config.toml") {
        const auto path = dir / name;
        std::ofstream file(path);
        file << content;
        return path;
    }

    TomlLoader loader_with(const std::string& content) {
        return TomlLoader(write(content), printer);
    }

    TomlLoader loader_without_file() { return TomlLoader(dir / "no_existe.toml", printer); }
};

}  // namespace

/* ------------------------------ archivo inválido ------------------------------ */

TEST_F(TomlLoaderTest, MissingFileUsesTheDefaults) {
    auto loader = loader_without_file();

    const auto game = loader.get_game_config();
    EXPECT_EQ(game.game_speed_seconds, DEFAULT_DAY_SECONDS);
    EXPECT_EQ(static_cast<int>(game.size_per_game), static_cast<int>(DEFAULT_SIZE_PER_GAME));

    const auto player = loader.get_player_config();
    EXPECT_EQ(player.initial_health, DEFAULT_INITIAL_LIFE);
    EXPECT_EQ(player.initial_energy, DEFAULT_INITIAL_ENERGY);
    EXPECT_EQ(player.weapon_damage, DEFAULT_WEAPON_DAMAGE);
}

TEST_F(TomlLoaderTest, FileWithInvalidSyntaxUsesTheDefaults) {
    auto loader = loader_with("esto no es [ toml valido = = =\n");

    EXPECT_EQ(loader.get_game_config().game_speed_seconds, DEFAULT_DAY_SECONDS);
    EXPECT_EQ(loader.get_player_config().initial_health, DEFAULT_INITIAL_LIFE);
}

TEST_F(TomlLoaderTest, EmptyFileUsesTheDefaults) {
    auto loader = loader_with("");

    EXPECT_EQ(loader.get_game_config().game_speed_seconds, DEFAULT_DAY_SECONDS);
    EXPECT_EQ(loader.get_traps_config().spikes_damage, DEFAULT_SPIKES_DAMAGE);
}

/* ------------------------------ get_game_config ------------------------------ */

TEST_F(TomlLoaderTest, GameStatsReadsTheSelectedSpeedAndTheMaxPlayers) {
    auto loader =
            loader_with(section(game_toml_key) + entry(day_speed_toml_key, text("slow")) +
                        entry(size_per_game_toml_key, 7) + section(day_speed_seconds_toml_key) +
                        entry("slow", VALID_DAY_SECONDS));

    const auto game = loader.get_game_config();
    EXPECT_EQ(game.game_speed_seconds, VALID_DAY_SECONDS);
    EXPECT_EQ(static_cast<int>(game.size_per_game), 7);
}

TEST_F(TomlLoaderTest, GameStatsUsesTheDefaultSecondsWhenTheSpeedNameIsUnknown) {
    auto loader =
            loader_with(section(game_toml_key) + entry(day_speed_toml_key, text("ultra_rapido")) +
                        section(day_speed_seconds_toml_key) + entry("slow", VALID_DAY_SECONDS));

    EXPECT_EQ(loader.get_game_config().game_speed_seconds, DEFAULT_DAY_SECONDS);
}

TEST_F(TomlLoaderTest, GameStatsUsesTheDefaultWhenTheSecondsAreZero) {
    auto loader = loader_with(section(game_toml_key) + entry(day_speed_toml_key, text("slow")) +
                              section(day_speed_seconds_toml_key) + entry("slow", 0));

    EXPECT_EQ(loader.get_game_config().game_speed_seconds, DEFAULT_DAY_SECONDS);
}

TEST_F(TomlLoaderTest, GameStatsUsesTheDefaultWhenTheDayDoesNotSplitIntoWholeTicks) {
    auto loader =
            loader_with(section(game_toml_key) + entry(day_speed_toml_key, text("slow")) +
                        section(day_speed_seconds_toml_key) + entry("slow", invalid_day_seconds()));

    EXPECT_EQ(loader.get_game_config().game_speed_seconds, DEFAULT_DAY_SECONDS);
}

TEST_F(TomlLoaderTest, GameStatsUsesTheDefaultWhenTheSecondsAreNegative) {
    auto loader = loader_with(section(game_toml_key) + entry(day_speed_toml_key, text("slow")) +
                              section(day_speed_seconds_toml_key) + entry("slow", -840));

    EXPECT_EQ(loader.get_game_config().game_speed_seconds, DEFAULT_DAY_SECONDS);
}

TEST_F(TomlLoaderTest, GameStatsUsesTheDefaultWhenMaxPlayersIsZero) {
    auto loader = loader_with(section(game_toml_key) + entry(size_per_game_toml_key, 0));

    EXPECT_EQ(static_cast<int>(loader.get_game_config().size_per_game),
              static_cast<int>(DEFAULT_SIZE_PER_GAME));
}

TEST_F(TomlLoaderTest, GameStatsUsesTheDefaultWhenMaxPlayersDoesNotFitInOneByte) {
    auto loader = loader_with(section(game_toml_key) + entry(size_per_game_toml_key, 300));

    EXPECT_EQ(static_cast<int>(loader.get_game_config().size_per_game),
              static_cast<int>(DEFAULT_SIZE_PER_GAME));
}

TEST_F(TomlLoaderTest, GameStatsUsesTheDefaultWhenMaxPlayersIsNotANumber) {
    auto loader =
            loader_with(section(game_toml_key) + entry(size_per_game_toml_key, text("muchos")));

    EXPECT_EQ(static_cast<int>(loader.get_game_config().size_per_game),
              static_cast<int>(DEFAULT_SIZE_PER_GAME));
}

/* ------------------------------ get_player_config ------------------------------ */

TEST_F(TomlLoaderTest, PlayerConfigReadsTheConfiguredValues) {
    auto loader = loader_with(section(player_toml_key) + entry(player_initial_life_toml_key, 250) +
                              entry(player_initial_energy_toml_key, 180) +
                              entry(player_weapon_damage_toml_key, 33));

    const auto player = loader.get_player_config();
    EXPECT_EQ(player.initial_health, 250);
    EXPECT_EQ(player.initial_energy, 180);
    EXPECT_EQ(player.weapon_damage, 33);
}

TEST_F(TomlLoaderTest, PlayerConfigUsesTheDefaultForAMissingKey) {
    auto loader = loader_with(section(player_toml_key) + entry(player_initial_life_toml_key, 250));

    const auto player = loader.get_player_config();
    EXPECT_EQ(player.initial_health, 250);
    EXPECT_EQ(player.initial_energy, DEFAULT_INITIAL_ENERGY);
    EXPECT_EQ(player.weapon_damage, DEFAULT_WEAPON_DAMAGE);
}

TEST_F(TomlLoaderTest, PlayerConfigUsesTheDefaultForEachZeroValue) {
    auto loader = loader_with(section(player_toml_key) + entry(player_initial_life_toml_key, 0) +
                              entry(player_initial_energy_toml_key, 0) +
                              entry(player_weapon_damage_toml_key, 0));

    const auto player = loader.get_player_config();
    EXPECT_EQ(player.initial_health, DEFAULT_INITIAL_LIFE);
    EXPECT_EQ(player.initial_energy, DEFAULT_INITIAL_ENERGY);
    EXPECT_EQ(player.weapon_damage, DEFAULT_WEAPON_DAMAGE);
}

TEST_F(TomlLoaderTest, PlayerConfigUsesTheDefaultForNegativeValues) {
    auto loader = loader_with(section(player_toml_key) + entry(player_initial_life_toml_key, -5));

    EXPECT_EQ(loader.get_player_config().initial_health, DEFAULT_INITIAL_LIFE);
}

/* ------------------------------ get_enemies_config ------------------------------ */

TEST_F(TomlLoaderTest, EnemiesConfigReadsTheValuesOfEachEnemy) {
    auto loader = loader_with(
            section(enemies_toml_key, enemy_skeleton_toml_key) + entry(enemies_life_toml_key, 111) +
            entry(enemies_damage_toml_key, 11) + section(enemies_toml_key, enemy_orc_toml_key) +
            entry(enemies_life_toml_key, 222) + entry(enemies_damage_toml_key, 22));

    const auto enemies = loader.get_enemies_config();
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::SKELETON).health, 111);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::SKELETON).damage, 11);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::ORC).health, 222);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::ORC).damage, 22);
}

TEST_F(TomlLoaderTest, EnemiesConfigWithoutFileHasTheDefaultsForEveryEnemy) {
    auto loader = loader_without_file();

    const auto enemies = loader.get_enemies_config();
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::SKELETON).health, DEFAULT_SKELETON_HEALTH);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::SKELETON).damage, DEFAULT_SKELETON_DAMAGE);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::ORC).health, DEFAULT_ORC_HEALTH);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::ORC).damage, DEFAULT_ORC_DAMAGE);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::FEMALE_VAMPIRE).health,
              DEFAULT_VAMPIRE_FEMALE_HEALTH);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::FEMALE_VAMPIRE).damage,
              DEFAULT_VAMPIRE_FEMALE_DAMAGE);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::MALE_VAMPIRE).health,
              DEFAULT_VAMPIRE_MALE_HEALTH);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::MALE_VAMPIRE).damage,
              DEFAULT_VAMPIRE_MALE_DAMAGE);
}

TEST_F(TomlLoaderTest, EnemiesConfigUsesTheDefaultForZeroHealthOrDamage) {
    auto loader = loader_with(section(enemies_toml_key, enemy_orc_toml_key) +
                              entry(enemies_life_toml_key, 0) + entry(enemies_damage_toml_key, 0));

    const auto orc = loader.get_enemies_config().get_enemy_config(EnemyType::ORC);
    EXPECT_EQ(orc.health, DEFAULT_ORC_HEALTH);
    EXPECT_EQ(orc.damage, DEFAULT_ORC_DAMAGE);
}

TEST_F(TomlLoaderTest, EnemiesConfigKeepsTheOtherEnemiesWhenOneIsInvalid) {
    auto loader = loader_with(
            section(enemies_toml_key, enemy_orc_toml_key) + entry(enemies_life_toml_key, 0) +
            section(enemies_toml_key, enemy_skeleton_toml_key) + entry(enemies_life_toml_key, 99));

    const auto enemies = loader.get_enemies_config();
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::ORC).health, DEFAULT_ORC_HEALTH);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::SKELETON).health, 99);
}

TEST_F(TomlLoaderTest, SkullsHaveNoHealthAndIgnoreAHealthKeyInTheFile) {
    auto loader = loader_with(section(enemies_toml_key, enemy_skull_blue_toml_key) +
                              entry(enemies_life_toml_key, 500));

    const auto enemies = loader.get_enemies_config();
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::BLUE_SKULL).health, NONE_HEALTH);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::GREEN_SKULL).health, NONE_HEALTH);
}

TEST_F(TomlLoaderTest, BlueAndGreenSkullAreStoredSeparately) {
    auto loader = loader_with(section(enemies_toml_key, enemy_skull_blue_toml_key) +
                              entry(enemies_damage_toml_key, 12) +
                              section(enemies_toml_key, enemy_skull_green_toml_key) +
                              entry(enemies_damage_toml_key, 24));

    const auto enemies = loader.get_enemies_config();
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::BLUE_SKULL).damage, 12);
    EXPECT_EQ(enemies.get_enemy_config(EnemyType::GREEN_SKULL).damage, 24);
}

/* ------------------------------ get_traps_config ------------------------------ */

TEST_F(TomlLoaderTest, TrapsConfigReadsTheConfiguredDamage) {
    auto loader = loader_with(section(traps_toml_key) + entry(traps_spikes_toml_key, 40) +
                              entry(traps_flamethrower_toml_key, 55));

    const auto traps = loader.get_traps_config();
    EXPECT_EQ(traps.spikes_damage, 40);
    EXPECT_EQ(traps.flamethrower_damage, 55);
}

TEST_F(TomlLoaderTest, TrapsConfigUsesTheDefaultsForMissingOrZeroValues) {
    auto loader = loader_with(section(traps_toml_key) + entry(traps_spikes_toml_key, 0));

    const auto traps = loader.get_traps_config();
    EXPECT_EQ(traps.spikes_damage, DEFAULT_SPIKES_DAMAGE);
    EXPECT_EQ(traps.flamethrower_damage, DEFAULT_FLAMETHROWER_DAMAGE);
}

/* ------------------------------ get_quality_config ------------------------------ */

TEST_F(TomlLoaderTest, QualityConfigReadsTheConfiguredMultipliers) {
    auto loader = loader_with(
            section(quality_multipliers_toml_key) + entry(quality_base_toml_key, 1.5) +
            entry(quality_good_toml_key, 2.5) + entry(quality_excellent_toml_key, 3.5) +
            entry(quality_incredible_toml_key, 5.5) + entry(quality_perfect_toml_key, 9.5));

    const auto quality = loader.get_quality_config();
    EXPECT_DOUBLE_EQ(quality.base_multiplier, 1.5);
    EXPECT_DOUBLE_EQ(quality.good_multiplier, 2.5);
    EXPECT_DOUBLE_EQ(quality.excellent_multiplier, 3.5);
    EXPECT_DOUBLE_EQ(quality.incredible_multiplier, 5.5);
    EXPECT_DOUBLE_EQ(quality.perfect_multiplier, 9.5);
}

TEST_F(TomlLoaderTest, QualityConfigWithoutFileHasTheDefaultMultipliers) {
    auto loader = loader_without_file();

    const auto quality = loader.get_quality_config();
    EXPECT_DOUBLE_EQ(quality.base_multiplier, DEFAULT_BASE_QUALITY_MULTIPLIER);
    EXPECT_DOUBLE_EQ(quality.good_multiplier, DEFAULT_GOOD_QUALITY_MULTIPLIER);
    EXPECT_DOUBLE_EQ(quality.excellent_multiplier, DEFAULT_EXCELLENT_QUALITY_MULTIPLIER);
    EXPECT_DOUBLE_EQ(quality.incredible_multiplier, DEFAULT_INCREDIBLE_QUALITY_MULTIPLIER);
    EXPECT_DOUBLE_EQ(quality.perfect_multiplier, DEFAULT_PERFECT_QUALITY_MULTIPLIER);
}

TEST_F(TomlLoaderTest, QualityConfigAcceptsAMultiplierWrittenAsAnInteger) {
    auto loader = loader_with(section(quality_multipliers_toml_key) +
                              entry(quality_perfect_toml_key, 10));

    EXPECT_DOUBLE_EQ(loader.get_quality_config().perfect_multiplier, 10.0);
}

/* ------------------------------ get_table_prices ------------------------------ */

TEST_F(TomlLoaderTest, PricesWithoutFileHaveTheDefaultOfEveryTable) {
    auto loader = loader_without_file();

    const auto prices = loader.get_table_prices();
    EXPECT_EQ(value_of(prices.get_price_of_crop(CropType::STRAWBERRY)), DEFAULT_STRAWBERRY_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_crop(CropType::GREEN_ONION)), DEFAULT_GREEN_ONION_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_crop(CropType::POTATO)), DEFAULT_POTATO_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_crop(CropType::PUMPKIN)), DEFAULT_PUMPKIN_PRICE);

    EXPECT_EQ(value_of(prices.get_price_of_seed(SeedType::STRAWBERRY)),
              DEFAULT_STRAWBERRY_SEED_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_seed(SeedType::PUMPKIN)), DEFAULT_PUMPKIN_SEED_PRICE);

    EXPECT_EQ(value_of(prices.get_price_of_ore(OreType::COAL)), DEFAULT_COAL_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_ore(OreType::LAPIS_LAZULI)), DEFAULT_LAPIS_LAZULI_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_ore(OreType::SILVER)), DEFAULT_SILVER_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_ore(OreType::GOLD)), DEFAULT_GOLD_PRICE);

    EXPECT_EQ(value_of(prices.get_price_of_animal(AnimalType::COW)), DEFAULT_COW_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_animal(AnimalType::CHICKEN)), DEFAULT_CHICKEN_PRICE);

    EXPECT_EQ(value_of(prices.get_price_of_product(ProductType::MILK)), DEFAULT_MILK_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_product(ProductType::EGG)), DEFAULT_EGG_PRICE);
}

TEST_F(TomlLoaderTest, PricesHaveAnEntryForEveryDecoration) {
    auto loader = loader_without_file();
    const auto prices = loader.get_table_prices();

    const auto first = static_cast<uint8_t>(ItemDecorationType::NONE) + 1;
    const auto last = static_cast<uint8_t>(ItemDecorationType::COUNT);
    for (uint8_t value = first; value < last; ++value) {
        EXPECT_NO_THROW(prices.get_price_of_decoration(static_cast<ItemDecorationType>(value)))
                << "falta el precio de la decoración con valor " << static_cast<int>(value);
    }
}

TEST_F(TomlLoaderTest, PricesReadTheConfiguredValuesOfEachSection) {
    auto loader = loader_with(
            section(prices_toml_key, prices_crops_toml_key) + entry(strawberry_toml_key, 101) +
            section(prices_toml_key, prices_seeds_toml_key) + entry(strawberry_toml_key, 102) +
            section(prices_toml_key, prices_ores_toml_key) + entry(gold_toml_key, 103) +
            section(prices_toml_key, prices_animals_toml_key) + entry(cow_toml_key, 104) +
            section(prices_toml_key, prices_decorations_toml_key) + entry(chair_toml_key, 105) +
            section(prices_toml_key, prices_products_toml_key) + entry(milk_toml_key, 106));

    const auto prices = loader.get_table_prices();
    EXPECT_EQ(value_of(prices.get_price_of_crop(CropType::STRAWBERRY)), 101u);
    EXPECT_EQ(value_of(prices.get_price_of_seed(SeedType::STRAWBERRY)), 102u);
    EXPECT_EQ(value_of(prices.get_price_of_ore(OreType::GOLD)), 103u);
    EXPECT_EQ(value_of(prices.get_price_of_animal(AnimalType::COW)), 104u);
    EXPECT_EQ(value_of(prices.get_price_of_decoration(ItemDecorationType::CHAIR)), 105u);
    EXPECT_EQ(value_of(prices.get_price_of_product(ProductType::MILK)), 106u);
}

TEST_F(TomlLoaderTest, PricesKeepTheDefaultOfTheEntriesThatAreNotInTheFile) {
    auto loader =
            loader_with(section(prices_toml_key, prices_ores_toml_key) + entry(gold_toml_key, 999));

    const auto prices = loader.get_table_prices();
    EXPECT_EQ(value_of(prices.get_price_of_ore(OreType::GOLD)), 999u);
    EXPECT_EQ(value_of(prices.get_price_of_ore(OreType::COAL)), DEFAULT_COAL_PRICE);
    EXPECT_EQ(value_of(prices.get_price_of_decoration(ItemDecorationType::TABLE)),
              DEFAULT_TABLE_PRICE);
}

TEST_F(TomlLoaderTest, PricesUseTheDefaultWhenAPriceIsZero) {
    auto loader = loader_with(section(prices_toml_key, prices_crops_toml_key) +
                              entry(pumpkin_toml_key, 0));

    EXPECT_EQ(value_of(loader.get_table_prices().get_price_of_crop(CropType::PUMPKIN)),
              DEFAULT_PUMPKIN_PRICE);
}

TEST_F(TomlLoaderTest, PricesUseTheDefaultWhenAPriceIsNegative) {
    auto loader = loader_with(section(prices_toml_key, prices_crops_toml_key) +
                              entry(pumpkin_toml_key, -10));

    EXPECT_EQ(value_of(loader.get_table_prices().get_price_of_crop(CropType::PUMPKIN)),
              DEFAULT_PUMPKIN_PRICE);
}

TEST_F(TomlLoaderTest, PricesUseTheDefaultWhenAPriceIsNotANumber) {
    auto loader = loader_with(section(prices_toml_key, prices_crops_toml_key) +
                              entry(pumpkin_toml_key, text("caro")));

    EXPECT_EQ(value_of(loader.get_table_prices().get_price_of_crop(CropType::PUMPKIN)),
              DEFAULT_PUMPKIN_PRICE);
}

TEST_F(TomlLoaderTest, CropAndSeedWithTheSameKeyAreReadFromTheirOwnSection) {
    auto loader = loader_with(section(prices_toml_key, prices_seeds_toml_key) +
                              entry(potato_toml_key, 77));

    const auto prices = loader.get_table_prices();
    EXPECT_EQ(value_of(prices.get_price_of_seed(SeedType::POTATO)), 77u);
    EXPECT_EQ(value_of(prices.get_price_of_crop(CropType::POTATO)), DEFAULT_POTATO_PRICE);
}
