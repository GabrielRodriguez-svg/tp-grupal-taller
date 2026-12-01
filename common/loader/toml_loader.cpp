#include "toml_loader.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <utility>

#include <toml++/impl/node.hpp>
#include <toml++/impl/node_view.hpp>
#include <toml++/impl/parse_error.hpp>
#include <toml++/impl/parser.hpp>

#include "common/constants.h"
#include "common/entity/animal_type.h"
#include "common/entity/enemy_type.h"
#include "common/loader/enemies_config.h"
#include "common/loader/enemy_config.h"
#include "common/loader/game_config.h"
#include "common/loader/player_config.h"
#include "common/loader/price_config.h"
#include "common/loader/prices_config.h"
#include "common/loader/quality_config.h"
#include "common/loader/trap_config.h"
#include "common/printer.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/decoration_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "common/protocol/inventory/product_type.h"
#include "common/protocol/inventory/seed_type.h"

#include "loader_constants.h"

TomlLoader::TomlLoader(const std::filesystem::path& path, Printer& printer): printer(printer) {
    try {
        tbl = toml::parse_file(path.string());
    } catch (const toml::parse_error& err) {
        printer.stderr(static_cast<std::string>(err.description()));
        printer.stderr("Error en el parseo del archivo config.toml, se procedera a tomar los "
                       "valores predeterminados del server");
    }
}


/* Private */

template <typename T>
T TomlLoader::read_positive(const toml::node_view<const toml::node>& node, T default_value,
                            const std::string& description) const {
    const T value = node.value_or(default_value);
    if (value == 0) {
        printer.stderr("Error: " + description +
                       " no puede ser nulo. Procede a usarse el valor default del server.");
        return default_value;
    }
    return value;
}

template <typename Enum>
std::map<Enum, PriceConfig> TomlLoader::load_prices(
        std::string_view section, std::initializer_list<PriceEntry<Enum>> entries) const {
    std::map<Enum, PriceConfig> prices{};
    for (const auto& entry: entries) {
        const std::string description =
                "el precio de " + std::string(entry.key) + " (" + std::string(section) + ")";
        const uint16_t price = read_positive<uint16_t>(tbl[prices_toml_key][section][entry.key],
                                                       entry.default_price, description);
        prices.emplace(entry.type, PriceConfig{.price = price});
    }
    return prices;
}


/* Public */

GameConfig TomlLoader::get_game_config() const {
    std::string game_day_speed =
            tbl[game_toml_key][day_speed_toml_key].value_or(std::string(DEFAULT_GAME_SPEED));
    uint32_t game_speed_seconds =
            tbl[day_speed_seconds_toml_key][game_day_speed].value_or(DEFAULT_DAY_SECONDS);
    if (game_speed_seconds == 0) {
        printer.stderr("No es posible usar velocidad del día con segundos en 0. Procede a usarse "
                       "el valor default del server");
        game_speed_seconds = DEFAULT_DAY_SECONDS;
    }

    if (game_speed_seconds > 0 &&
        (TICKS_PER_SECOND * game_speed_seconds) % DAY_LENGTH_MINUTES != 0) {
        printer.stderr("No es posible usar velocidad del día con segundos no divisibles por 1200. "
                       "Procede a usarse "
                       "el valor default del server");
        game_speed_seconds = DEFAULT_DAY_SECONDS;
    }

    uint8_t game_size = tbl[game_toml_key][size_per_game_toml_key].value_or(DEFAULT_SIZE_PER_GAME);
    if (game_size == 0) {
        printer.stderr("No es posible usar cantidad de jugadores minimo con cero por partida. "
                       "Procede a usarse el valor default del server");
        game_size = DEFAULT_SIZE_PER_GAME;
    }

    return GameConfig{.game_speed_seconds = game_speed_seconds, .size_per_game = game_size};
}

PlayerConfig TomlLoader::get_player_config() const {
    const auto player = tbl[player_toml_key];
    return PlayerConfig{
            .initial_health = read_positive<uint16_t>(player[player_initial_life_toml_key],
                                                      DEFAULT_INITIAL_LIFE, "la vida inicial"),
            .initial_energy = read_positive<uint16_t>(player[player_initial_energy_toml_key],
                                                      DEFAULT_INITIAL_ENERGY, "la energía inicial"),
            .weapon_damage = read_positive<uint16_t>(player[player_weapon_damage_toml_key],
                                                     DEFAULT_WEAPON_DAMAGE, "el daño del arma")};
}

EnemiesConfig TomlLoader::get_enemies_config() const {
    struct EnemyEntry {
        EnemyType type;
        std::string_view key;
        std::string_view name;
        uint16_t default_health;  // NONE_HEALTH si no tiene vida (calaveras)
        uint16_t default_damage;
    };

    const std::array<EnemyEntry, 6> entries{{
            {EnemyType::SKELETON, enemy_skeleton_toml_key, "esqueleto", DEFAULT_SKELETON_HEALTH,
             DEFAULT_SKELETON_DAMAGE},
            {EnemyType::ORC, enemy_orc_toml_key, "orco", DEFAULT_ORC_HEALTH, DEFAULT_ORC_DAMAGE},
            {EnemyType::FEMALE_VAMPIRE, enemy_vampire_f_toml_key, "vampiro femenino",
             DEFAULT_VAMPIRE_FEMALE_HEALTH, DEFAULT_VAMPIRE_FEMALE_DAMAGE},
            {EnemyType::MALE_VAMPIRE, enemy_vampire_m_toml_key, "vampiro masculino",
             DEFAULT_VAMPIRE_MALE_HEALTH, DEFAULT_VAMPIRE_MALE_DAMAGE},
            {EnemyType::BLUE_SKULL, enemy_skull_blue_toml_key, "calavera azul", NONE_HEALTH,
             DEFAULT_BLUE_SKULL_DAMAGE},
            {EnemyType::GREEN_SKULL, enemy_skull_green_toml_key, "calavera verde", NONE_HEALTH,
             DEFAULT_GREEN_SKULL_DAMAGE},
    }};

    std::map<EnemyType, EnemyConfig> config_of_all_enemies{};
    for (const auto& entry: entries) {
        const auto enemy = tbl[enemies_toml_key][entry.key];
        const std::string name(entry.name);

        uint16_t health = NONE_HEALTH;
        if (entry.default_health != NONE_HEALTH) {
            health = read_positive<uint16_t>(enemy[enemies_life_toml_key], entry.default_health,
                                             "la vida del enemigo " + name);
        }
        const uint16_t damage =
                read_positive<uint16_t>(enemy[enemies_damage_toml_key], entry.default_damage,
                                        "el daño del enemigo " + name);

        config_of_all_enemies.emplace(entry.type, EnemyConfig{.health = health, .damage = damage});
    }

    return EnemiesConfig(std::move(config_of_all_enemies));
}


TrapConfig TomlLoader::get_traps_config() const {
    const auto traps = tbl[traps_toml_key];
    return TrapConfig{
            .spikes_damage = read_positive<uint16_t>(
                    traps[traps_spikes_toml_key], DEFAULT_SPIKES_DAMAGE, "el daño de los pinches"),
            .flamethrower_damage = read_positive<uint16_t>(traps[traps_flamethrower_toml_key],
                                                           DEFAULT_FLAMETHROWER_DAMAGE,
                                                           "el daño del lanzallamas")};
}

QualityConfig TomlLoader::get_quality_config() const {
    const auto quality = tbl[quality_multipliers_toml_key];

    return QualityConfig{
            .base_multiplier =
                    quality[quality_base_toml_key].value_or(DEFAULT_BASE_QUALITY_MULTIPLIER),
            .good_multiplier =
                    quality[quality_good_toml_key].value_or(DEFAULT_GOOD_QUALITY_MULTIPLIER),
            .excellent_multiplier = quality[quality_excellent_toml_key].value_or(
                    DEFAULT_EXCELLENT_QUALITY_MULTIPLIER),
            .incredible_multiplier = quality[quality_incredible_toml_key].value_or(
                    DEFAULT_INCREDIBLE_QUALITY_MULTIPLIER),
            .perfect_multiplier =
                    quality[quality_perfect_toml_key].value_or(DEFAULT_PERFECT_QUALITY_MULTIPLIER)};
}

PricesConfig TomlLoader::get_table_prices() const {
    auto crops = load_prices<CropType>(
            prices_crops_toml_key,
            {
                    {CropType::STRAWBERRY, strawberry_toml_key, DEFAULT_STRAWBERRY_PRICE},
                    {CropType::GREEN_ONION, green_onion_toml_key, DEFAULT_GREEN_ONION_PRICE},
                    {CropType::POTATO, potato_toml_key, DEFAULT_POTATO_PRICE},
                    {CropType::PUMPKIN, pumpkin_toml_key, DEFAULT_PUMPKIN_PRICE},
            });

    auto seeds = load_prices<SeedType>(
            prices_seeds_toml_key,
            {
                    {SeedType::STRAWBERRY, strawberry_toml_key, DEFAULT_STRAWBERRY_SEED_PRICE},
                    {SeedType::GREEN_ONION, green_onion_toml_key, DEFAULT_GREEN_ONION_SEED_PRICE},
                    {SeedType::POTATO, potato_toml_key, DEFAULT_POTATO_SEED_PRICE},
                    {SeedType::PUMPKIN, pumpkin_toml_key, DEFAULT_PUMPKIN_SEED_PRICE},
            });

    auto ores = load_prices<OreType>(
            prices_ores_toml_key,
            {
                    {OreType::COAL, coal_toml_key, DEFAULT_COAL_PRICE},
                    {OreType::LAPIS_LAZULI, lapis_lazuli_toml_key, DEFAULT_LAPIS_LAZULI_PRICE},
                    {OreType::SILVER, silver_toml_key, DEFAULT_SILVER_PRICE},
                    {OreType::GOLD, gold_toml_key, DEFAULT_GOLD_PRICE},
            });

    auto animals = load_prices<AnimalType>(
            prices_animals_toml_key,
            {
                    {AnimalType::COW, cow_toml_key, DEFAULT_COW_PRICE},
                    {AnimalType::CHICKEN, chicken_toml_key, DEFAULT_CHICKEN_PRICE},
            });

    auto decorations = load_prices<ItemDecorationType>(
            prices_decorations_toml_key,
            {
                    {ItemDecorationType::CHAIR, chair_toml_key, DEFAULT_CHAIR_PRICE},
                    {ItemDecorationType::SMALL_TABLE, small_table_toml_key,
                     DEFAULT_SMALL_TABLE_PRICE},
                    {ItemDecorationType::TABLE, table_toml_key, DEFAULT_TABLE_PRICE},
                    {ItemDecorationType::ARMCHAIR, armchair_toml_key, DEFAULT_ARMCHAIR_PRICE},
                    {ItemDecorationType::LIBRARY, library_toml_key, DEFAULT_LIBRARY_PRICE},
                    {ItemDecorationType::DRESSER, dresser_toml_key, DEFAULT_DRESSER_PRICE},
                    {ItemDecorationType::POT, pot_toml_key, DEFAULT_POT_PRICE},
                    {ItemDecorationType::LAMP, lamp_toml_key, DEFAULT_LAMP_PRICE},
                    {ItemDecorationType::SMALL_RUG, small_rug_toml_key, DEFAULT_SMALL_RUG_PRICE},
                    {ItemDecorationType::LARGE_RUG, large_rug_toml_key, DEFAULT_LARGE_RUG_PRICE},
                    {ItemDecorationType::FIRE_PLACE, fire_place_toml_key, DEFAULT_FIRE_PLACE_PRICE},
                    {ItemDecorationType::PIANO, piano_toml_key, DEFAULT_PIANO_PRICE},
                    {ItemDecorationType::TV, tv_toml_key, DEFAULT_TV_PRICE},
                    {ItemDecorationType::PICTURE_LEDGE, picture_ledge_toml_key,
                     DEFAULT_PICTURE_LEDGE_PRICE},
            });

    const auto chest_price = read_positive<uint16_t>(
            tbl[prices_toml_key][prices_decorations_toml_key][chest_toml_key], DEFAULT_CHEST_PRICE,
            "el precio de chest (decorations)");

    auto products =
            load_prices<ProductType>(prices_products_toml_key,
                                     {
                                             {ProductType::MILK, milk_toml_key, DEFAULT_MILK_PRICE},
                                             {ProductType::EGG, egg_toml_key, DEFAULT_EGG_PRICE},
                                     });

    return PricesConfig(std::move(decorations), std::move(ores), std::move(animals),
                        std::move(crops), std::move(seeds), std::move(products),
                        PriceConfig{.price = chest_price});
}
