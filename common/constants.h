#ifndef __CONSTANTS_H__
#define __CONSTANTS_H__

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

using UserID = uint16_t;
using GameID = uint16_t;
using SubzoneID = uint8_t;
using MapID = uint8_t;


constexpr std::string_view ALPHABET =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

constexpr int MAX_PLAYERS = 4;

constexpr std::string_view GAME_NAME = "Stardew Valley";
constexpr int SCREEN_WIDTH = 960;
constexpr int SCREEN_HEIGHT = 960;

constexpr std::string_view PUERTO = "8080";
constexpr std::string_view DIRECCION = "localhost";

constexpr int TICKS_PER_SECOND = 30;
constexpr std::chrono::nanoseconds TICK_PERIOD{
        1'000'000'000 / TICKS_PER_SECOND};  // tiempo que pasa entre un tick y otro.
                                            // Por ahora 30 ticks por segundo
                                            // mil millones ns = 1 segundo


constexpr uint32_t ticks_from_seconds(double seconds) {
    return static_cast<uint32_t>(seconds * TICKS_PER_SECOND);
}

constexpr std::string_view DEFAULT_GAME_SPEED = "medium";
constexpr uint16_t DEFAULT_DAY_SECONDS = 840;  // medium
constexpr uint8_t DEFAULT_SIZE_PER_GAME = 4;

constexpr int DAY_LENGTH_MINUTES = 1200;
constexpr float TILE_SIZE = 1.0f;
constexpr float TILE_CENTER_OFFSET = TILE_SIZE / 2.0f;
constexpr float HITBOX_CENTER_FACTOR = 0.5f;
constexpr float PLAYER_INTERACTION_RANGE = 1.5f;

constexpr int TICKS_PER_DAY = DEFAULT_DAY_SECONDS * TICKS_PER_SECOND;
static_assert(TICKS_PER_DAY % DAY_LENGTH_MINUTES == 0);
constexpr int TICKS_PER_GAME_MINUTE = TICKS_PER_DAY / DAY_LENGTH_MINUTES;

/* VALORES DEFAULT DEL SERVER */

constexpr uint16_t DEFAULT_INITIAL_LIFE = 100;
constexpr uint16_t DEFAULT_INITIAL_ENERGY = 100;
constexpr uint16_t DEFAULT_WEAPON_DAMAGE = 5;
constexpr float SWORD_ATTACK_RANGE = 1.25f;

constexpr uint16_t DEFAULT_SKELETON_HEALTH = 30;
constexpr uint16_t DEFAULT_SKELETON_DAMAGE = 5;
constexpr uint16_t DEFAULT_ORC_HEALTH = 60;
constexpr uint16_t DEFAULT_ORC_DAMAGE = 10;
constexpr uint16_t DEFAULT_VAMPIRE_FEMALE_HEALTH = 80;
constexpr uint16_t DEFAULT_VAMPIRE_FEMALE_DAMAGE = 10;
constexpr uint16_t DEFAULT_VAMPIRE_MALE_HEALTH = 80;
constexpr uint16_t DEFAULT_VAMPIRE_MALE_DAMAGE = 15;
constexpr uint16_t DEFAULT_BLUE_SKULL_DAMAGE = 10;
constexpr uint16_t DEFAULT_GREEN_SKULL_DAMAGE = 10;

constexpr uint16_t NONE_HEALTH = 0;
constexpr uint16_t NONE_DAMAGE = 0;

constexpr uint16_t DEFAULT_SPIKES_DAMAGE = 10;
constexpr uint16_t DEFAULT_FLAMETHROWER_DAMAGE = 15;

constexpr double DEFAULT_BASE_QUALITY_MULTIPLIER = 1.0;
constexpr double DEFAULT_GOOD_QUALITY_MULTIPLIER = 1.25;
constexpr double DEFAULT_EXCELLENT_QUALITY_MULTIPLIER = 2.0;
constexpr double DEFAULT_INCREDIBLE_QUALITY_MULTIPLIER = 4.0;
constexpr double DEFAULT_PERFECT_QUALITY_MULTIPLIER = 8.0;

constexpr uint16_t DEFAULT_STRAWBERRY_PRICE = 25;
constexpr uint16_t DEFAULT_GREEN_ONION_PRICE = 12;
constexpr uint16_t DEFAULT_POTATO_PRICE = 18;
constexpr uint16_t DEFAULT_PUMPKIN_PRICE = 50;

constexpr uint16_t DEFAULT_STRAWBERRY_SEED_PRICE = 10;
constexpr uint16_t DEFAULT_GREEN_ONION_SEED_PRICE = 5;
constexpr uint16_t DEFAULT_POTATO_SEED_PRICE = 8;
constexpr uint16_t DEFAULT_PUMPKIN_SEED_PRICE = 20;

constexpr uint16_t DEFAULT_COAL_PRICE = 10;
constexpr uint16_t DEFAULT_LAPIS_LAZULI_PRICE = 40;
constexpr uint16_t DEFAULT_SILVER_PRICE = 50;
constexpr uint16_t DEFAULT_GOLD_PRICE = 80;

constexpr uint16_t DEFAULT_COW_PRICE = 80;
constexpr uint16_t DEFAULT_CHICKEN_PRICE = 20;

constexpr uint16_t DEFAULT_CHAIR_PRICE = 20;
constexpr uint16_t DEFAULT_SMALL_TABLE_PRICE = 30;
constexpr uint16_t DEFAULT_TABLE_PRICE = 60;
constexpr uint16_t DEFAULT_ARMCHAIR_PRICE = 80;
constexpr uint16_t DEFAULT_LIBRARY_PRICE = 120;
constexpr uint16_t DEFAULT_DRESSER_PRICE = 90;
constexpr uint16_t DEFAULT_POT_PRICE = 15;
constexpr uint16_t DEFAULT_LAMP_PRICE = 25;
constexpr uint16_t DEFAULT_SMALL_RUG_PRICE = 40;
constexpr uint16_t DEFAULT_LARGE_RUG_PRICE = 100;
constexpr uint16_t DEFAULT_FIRE_PLACE_PRICE = 150;
constexpr uint16_t DEFAULT_PIANO_PRICE = 200;
constexpr uint16_t DEFAULT_TV_PRICE = 180;
constexpr uint16_t DEFAULT_PICTURE_LEDGE_PRICE = 35;
constexpr uint16_t DEFAULT_CHEST_PRICE = 50;

constexpr uint16_t DEFAULT_MILK_PRICE = 30;
constexpr uint16_t DEFAULT_EGG_PRICE = 3;

constexpr int GROWTH_STAGES = 6;  // las etapas de crecimiento de las plantas que representan los
                                  // sprites desde semilla hasta lista


constexpr uint8_t COW_DAYS_TO_PRODUCT = 2;
constexpr uint8_t CHICKEN_DAYS_TO_PRODUCT = 1;
constexpr uint8_t MAX_COWS_PER_FARM = 5;
constexpr uint8_t MAX_CHICKENS_PER_FARM = 10;
constexpr uint8_t INITIAL_FARM_COW_COUNT = 1;
constexpr uint8_t INITIAL_FARM_CHICKEN_COUNT = 1;
constexpr uint8_t ANIMAL_PRODUCT_BATCH_SIZE = 1;
constexpr double ANIMAL_BASE_SPEED = 1.0;
constexpr uint32_t ANIMAL_DIRECTION_MIN_TICKS = 30;
constexpr uint32_t ANIMAL_DIRECTION_MAX_TICKS = 120;
constexpr uint16_t ANIMAL_NO_PENDING_PRODUCTS = 0;
constexpr float PROJECTILE_HITBOX_SIZE = 0.2f;
constexpr float PROJECTILE_DIRECTION_COMPONENT = 1.0f;
constexpr float PROJECTILE_NEUTRAL_AXIS_COMPONENT = 0.0f;

constexpr float ANIMAL_OFFSET_X = 0.2f;
constexpr float ANIMAL_OFFSET_Y = 0.35f;
constexpr float ANIMAL_WIDTH = 0.6f;
constexpr float ANIMAL_HEIGHT = 0.5f;

/* HITBOX DEL SERVER */


/* DEFAULT HITBOX */

constexpr float DEFAULT_HITBOX_OFFSET_X = 0.0f;
constexpr float DEFAULT_HITBOX_OFFSET_Y = 0.0f;
constexpr float DEFAULT_HITBOX_WIDTH = 1.0f;
constexpr float DEFAULT_HITBOX_HEIGHT = 1.0f;

/* PLAYER HITBOX */
constexpr float PLAYER_OFFSET_X = 0.2f;
constexpr float PLAYER_OFFSET_Y = 0.7f;
constexpr float PLAYER_WIDTH = 0.6f;
constexpr float PLAYER_HEIGHT = 0.3f;

/* NPC HITBOX */

/* misma que player, pero se puede modificar */
constexpr float NPC_OFFSET_X = 0.3f;
constexpr float NPC_OFFSET_Y = 0.6f;
constexpr float NPC_WIDTH = 0.4f;
constexpr float NPC_HEIGHT = 0.3f;

/* ENEMIES HITBOX */

constexpr float SKULL_OFFSET_X = 0.25f;
constexpr float SKULL_OFFSET_Y = 0.25f;
constexpr float SKULL_WIDTH = 0.50f;
constexpr float SKULL_HEIGHT = 0.50f;

/* común a todos los enemigos de melee (orco, vampiro (f/m), esqueleto)*/
constexpr float GROUND_ENEMY_WIDTH = 0.6f;
constexpr float GROUND_ENEMY_HEIGHT = 0.5f;
constexpr float GROUND_ENEMY_OFFSET_X = 0.2f;
constexpr float GROUND_ENEMY_OFFSET_Y = 0.5f;


/* TIME STATES */


/* PLAYER */

constexpr uint32_t PLAYER_ATTACK_WINDUP = TICKS_PER_SECOND * 15 / 100;
constexpr uint32_t PLAYER_ATTACK_ACTIVE = TICKS_PER_SECOND * 10 / 100;
constexpr uint32_t PLAYER_ATTACK_RECOVERY = TICKS_PER_SECOND * 25 / 100;

constexpr uint32_t PLAYER_ATTACK_DURATION =
        PLAYER_ATTACK_WINDUP + PLAYER_ATTACK_ACTIVE + PLAYER_ATTACK_RECOVERY;

constexpr uint32_t PLAYER_ATTACK_COOLDOWN = ticks_from_seconds(0.5);

constexpr uint32_t PLAYER_HURT_DURATION = TICKS_PER_SECOND * 30 / 100;

constexpr uint32_t PLAYER_USING_TOOL_DURATION = TICKS_PER_SECOND * 10 / 100;

constexpr uint32_t PLAYER_DEAD_DURATION = TICKS_PER_SECOND;  // 1 segundo


/* ENEMIES */

/* CALAVERA */
constexpr uint32_t SKULL_ATTACK_DURATION = ticks_from_seconds(0.5);
constexpr uint32_t SKULL_ATTACK_COOLDOWN = ticks_from_seconds(2.0);
constexpr float SKULL_STOP_DISTANCE = 2.5f;
constexpr float SKULL_ATTACK_RANGE = 4.0f;
constexpr float SKULL_BASE_SPEED = 1.2f;
constexpr float FLAME_BASE_SPEED = 4.5f;
constexpr float FLAME_GREEN_SPEED_FACTOR = 0.5f;
constexpr uint16_t FLAME_GREEN_DAMAGE_FACTOR = 2;

/* ESQUELETO */
constexpr float SKELETON_SPEED = 1.2f;
constexpr float SKELETON_STOP_DISTANCE = 0.8f;
constexpr float SKELETON_ATTACK_RANGE = 1.0f;
constexpr uint32_t SKELETON_HURT_DURATION = ticks_from_seconds(0.4);
constexpr uint32_t SKELETON_ATTACK_DURATION = ticks_from_seconds(0.4);
constexpr uint32_t SKELETON_ATTACK_COOLDOWN = ticks_from_seconds(1.0);
constexpr uint32_t SKELETON_REVIVE_DELAY = ticks_from_seconds(10.0);

/* ORCO */
constexpr float ORC_SPEED = 1.35f;
constexpr float ORC_STOP_DISTANCE = 0.8f;
constexpr float ORC_ATTACK_RANGE = 1.0f;
constexpr uint32_t ORC_HURT_DURATION = ticks_from_seconds(0.4);
constexpr uint32_t ORC_ATTACK_DURATION = ticks_from_seconds(0.4);
constexpr uint32_t ORC_ATTACK_COOLDOWN = ticks_from_seconds(1.2);
constexpr float ORC_SILVER_DROP_CHANCE = 0.20f;
constexpr uint8_t ORC_GROUP_MIN = 1;
constexpr uint8_t ORC_GROUP_MAX = 2;

/* VAMPIRO */
constexpr float VAMPIRE_FEMALE_SPEED = 1.2f;  // la vampira es más rápida
constexpr float VAMPIRE_MALE_SPEED = 1.1f;    // el daño mayor sale del .toml
constexpr float VAMPIRE_STOP_DISTANCE = 0.8f;
constexpr float VAMPIRE_ATTACK_RANGE = 1.0f;
constexpr uint32_t VAMPIRE_HURT_DURATION = ticks_from_seconds(0.4);
constexpr uint32_t VAMPIRE_ATTACK_DURATION = ticks_from_seconds(0.4);
constexpr uint32_t VAMPIRE_ATTACK_COOLDOWN = ticks_from_seconds(0.8);
constexpr float VAMPIRE_FRENZY_FACTOR = 2.0f;  // duplica su habilidad (velocidad o daño)
constexpr uint32_t VAMPIRE_REVIVE_DELAY = ticks_from_seconds(5.0);
constexpr float VAMPIRE_BLOOD_RADIUS = 3.0f;

/* DUNGEON */

constexpr uint8_t DUNGEON_LEVEL_COUNT = 10;
constexpr uint8_t DUNGEON_FIRST_LEVEL = 1;
constexpr uint8_t DUNGEON_FIRST_GOLD_LEVEL = 5;
constexpr uint8_t DUNGEON_ORE_NODES_PER_LEVEL = 4;
constexpr uint8_t DUNGEON_ABANDONED_CHESTS_PER_LEVEL = 1;
constexpr double DUNGEON_ENEMY_GOLD_DROP_CHANCE = 0.20;
constexpr double DUNGEON_LAPIS_BREAK_CHANCE = 0.15;
constexpr double DUNGEON_SILVER_ORC_HORDE_CHANCE = 0.10;
constexpr double DUNGEON_COAL_SPAWN_WEIGHT = 0.55;
constexpr double DUNGEON_LAPIS_SPAWN_WEIGHT = 0.25;
constexpr double DUNGEON_SILVER_SPAWN_WEIGHT = 0.15;
constexpr double DUNGEON_GOLD_SPAWN_WEIGHT = 0.05;
constexpr uint8_t DUNGEON_COAL_MINING_HITS = 1;
constexpr uint8_t DUNGEON_LAPIS_MINING_HITS = 2;
constexpr uint8_t DUNGEON_SILVER_MINING_HITS = 3;
constexpr uint8_t DUNGEON_GOLD_MINING_HITS = 4;
constexpr uint8_t DUNGEON_CHEST_GOLD_MIN = 1;
constexpr uint8_t DUNGEON_CHEST_GOLD_MAX = 4;
constexpr uint8_t DUNGEON_SKULL_VARIANT_COUNT = 2;
constexpr int DUNGEON_SKULL_VARIANT_FIRST_INDEX = 0;
constexpr int MAX_RANDOM_SPAWN_ATTEMPTS = 100;
constexpr uint8_t PERCENTAGE_SCALE = 100;
constexpr uint8_t PLAYER_SERIOUS_INJURY_HEALTH_PERCENT = 20;

/* COMMUNITY CENTER */

constexpr uint16_t COMMUNITY_CENTER_CROPS_REQUIRED_PER_TYPE = 3;
constexpr uint16_t COMMUNITY_CENTER_COAL_REQUIRED = 10;
constexpr uint16_t COMMUNITY_CENTER_LAPIS_REQUIRED = 7;
constexpr uint16_t COMMUNITY_CENTER_SILVER_REQUIRED = 5;
constexpr uint16_t COMMUNITY_CENTER_GOLD_REQUIRED = 3;
constexpr uint16_t COMMUNITY_CENTER_MILK_REQUIRED = 5;
constexpr uint16_t COMMUNITY_CENTER_EGGS_REQUIRED = 10;
constexpr uint32_t COMMUNITY_CENTER_COINS_REQUIRED = 10000;
constexpr uint8_t COMMUNITY_CENTER_ORCS_REQUIRED = 4;
constexpr uint8_t COMMUNITY_CENTER_VAMPIRES_REQUIRED = 2;
constexpr uint8_t COMMUNITY_CENTER_SKELETON_ROOMS_REQUIRED = 3;
constexpr uint8_t COMMUNITY_CENTER_SKELETON_ROOM_STEP = 1;
constexpr uint8_t COMMUNITY_CENTER_CROP_SEED_REWARD = 5;
constexpr uint16_t COMMUNITY_CENTER_METALS_COIN_REWARD = 500;
constexpr uint8_t COMMUNITY_CENTER_COW_REWARD = 1;
constexpr uint8_t COMMUNITY_CENTER_CHICKEN_REWARD = 2;

constexpr uint32_t SPIKES_TRAP_ACTIVE_TIME = 1 * TICKS_PER_SECOND; /* medido en segundos por tick */
constexpr uint32_t SPIKES_TRAP_INACTIVE_TIME = 3 * TICKS_PER_SECOND; /* medido en segundos */

constexpr uint32_t FLAMETHROWER_ACTIVE_TIME = 2 * TICKS_PER_SECOND;   /* medido en segundos */
constexpr uint32_t FLAMETHROWER_INACTIVE_TIME = 4 * TICKS_PER_SECOND; /* medido en segundos */


/* ENERGY CONSTANTS */

constexpr uint16_t PICKAXE_ENERGY = 2;
constexpr uint16_t SHOVEL_ENERGY = 2;
constexpr uint16_t WATERING_CAN_ENERGY = 1;
constexpr uint16_t SWORD_ENERGY = 1;


#endif  // __CONSTANTS_H__
