#ifndef __LOADER_CONSTANTS_H__
#define __LOADER_CONSTANTS_H__

#include <string_view>

#include <nlohmann/json_fwd.hpp>


// this file is only for constants used for loader (includes strings keys, enums, etc)

using json = nlohmann::json;

constexpr std::string_view id_json_key = "id";
constexpr std::string_view format_version_json_key = "format_version";
constexpr std::string_view type_json_key = "type";
constexpr std::string_view width_json_key = "width";
constexpr std::string_view height_json_key = "height";
constexpr std::string_view tile_size_json_key = "tile_size";
constexpr std::string_view triggers_json_key = "triggers";
constexpr std::string_view subzones_json_key = "subzones";
constexpr std::string_view subzone_json_key = "subzone";  // for obtain the value o level : 0...
constexpr std::string_view layers_json_key = "layers";    // key for obtain layers
constexpr std::string_view tiles_json_key = "tiles";
constexpr std::string_view collision_json_key = "collision";
constexpr std::string_view prefab_placements_json_key = "prefabPlacements";
constexpr std::string_view layer_json_key = "layer";
constexpr std::string_view prefab_id_json_key = "prefabId";
constexpr std::string_view tileset_id_json_key = "tilesetId";
constexpr std::string_view name_json_key = "name";
constexpr std::string_view zones_json_key = "zones";
constexpr std::string_view file_json_key = "file";
constexpr std::string_view to_json_key = "to";
constexpr std::string_view x_json_key = "x";
constexpr std::string_view y_json_key = "y";

constexpr std::string_view game_toml_key = "game";
constexpr std::string_view day_speed_toml_key = "day_speed";
constexpr std::string_view size_per_game_toml_key = "max_players";

constexpr std::string_view day_speed_seconds_toml_key = "day_speed_seconds";
constexpr std::string_view day_speed_seconds_slow_toml_key = "slow";
constexpr std::string_view day_speed_seconds_medium_toml_key = "medium";
constexpr std::string_view day_speed_seconds_fast_toml_key = "fast";


constexpr std::string_view player_toml_key = "player";
constexpr std::string_view player_initial_life_toml_key = "initial_health";
constexpr std::string_view player_initial_energy_toml_key = "initial_energy";
constexpr std::string_view player_weapon_damage_toml_key = "weapon_damage";

constexpr std::string_view enemies_toml_key = "enemies";
constexpr std::string_view enemies_life_toml_key = "health";
constexpr std::string_view enemies_damage_toml_key = "damage";
constexpr std::string_view enemy_skeleton_toml_key = "skeleton";
constexpr std::string_view enemy_orc_toml_key = "orc";
constexpr std::string_view enemy_vampire_f_toml_key = "vampire_female";
constexpr std::string_view enemy_vampire_m_toml_key = "vampire_male";
constexpr std::string_view enemy_skull_blue_toml_key = "skull_blue_flame";
constexpr std::string_view enemy_skull_green_toml_key = "skull_green_flame";

constexpr std::string_view traps_toml_key = "traps";
constexpr std::string_view traps_spikes_toml_key = "spikes_damage";
constexpr std::string_view traps_flamethrower_toml_key = "flamethrower_damage";

constexpr std::string_view prices_toml_key = "prices";
constexpr std::string_view prices_crops_toml_key = "crops";
constexpr std::string_view prices_seeds_toml_key = "seeds";
constexpr std::string_view prices_ores_toml_key = "ores";
constexpr std::string_view prices_animals_toml_key = "animals";
constexpr std::string_view prices_decorations_toml_key = "decorations";
constexpr std::string_view chest_toml_key = "chest";

constexpr std::string_view strawberry_toml_key = "strawberry";
constexpr std::string_view green_onion_toml_key = "green_onion";
constexpr std::string_view potato_toml_key = "potato";
constexpr std::string_view pumpkin_toml_key = "pumpkin";

constexpr std::string_view coal_toml_key = "coal";
constexpr std::string_view lapis_lazuli_toml_key = "lapis_lazuli";
constexpr std::string_view silver_toml_key = "silver";
constexpr std::string_view gold_toml_key = "gold";

constexpr std::string_view cow_toml_key = "cow";
constexpr std::string_view chicken_toml_key = "chicken";

constexpr std::string_view chair_toml_key = "chair";
constexpr std::string_view small_table_toml_key = "small_table";
constexpr std::string_view table_toml_key = "table";
constexpr std::string_view armchair_toml_key = "armchair";
constexpr std::string_view library_toml_key = "library";
constexpr std::string_view dresser_toml_key = "dresser";
constexpr std::string_view pot_toml_key = "pot";
constexpr std::string_view lamp_toml_key = "lamp";
constexpr std::string_view small_rug_toml_key = "small_rug";
constexpr std::string_view large_rug_toml_key = "large_rug";
constexpr std::string_view fire_place_toml_key = "fire_place";
constexpr std::string_view piano_toml_key = "piano";
constexpr std::string_view tv_toml_key = "tv";
constexpr std::string_view picture_ledge_toml_key = "picture_ledge";

constexpr std::string_view quality_multipliers_toml_key = "quality_multipliers";
constexpr std::string_view quality_base_toml_key = "base";
constexpr std::string_view quality_good_toml_key = "good";
constexpr std::string_view quality_excellent_toml_key = "excellent";
constexpr std::string_view quality_incredible_toml_key = "incredible";
constexpr std::string_view quality_perfect_toml_key = "perfect";

constexpr std::string_view prices_products_toml_key = "animal_products";
constexpr std::string_view milk_toml_key = "milk";
constexpr std::string_view egg_toml_key = "egg";


#endif  // __LOADER_CONSTANTS_H__
