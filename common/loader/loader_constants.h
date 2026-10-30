#ifndef __LOADER_CONSTANTS_H__
#define __LOADER_CONSTANTS_H__

#include <string_view>

#include <nlohmann/json_fwd.hpp>


// this file is only for constants used for loader (includes strings keys, enums, etc)

using json = nlohmann::json;

constexpr std::string_view id_json_key = "id";
constexpr std::string_view type_json_key = "type";
constexpr std::string_view width_json_key = "width";
constexpr std::string_view height_json_key = "height";
constexpr std::string_view tile_size_json_key = "tile_size";
constexpr std::string_view triggers_json_key = "triggers";
constexpr std::string_view subzones_json_key = "levels";
constexpr std::string_view subzone_json_key =
        "level";  // for obtain the value o level : 0... level : 1, etc
constexpr std::string_view layers_json_key = "layers";  // key for obtain layers
constexpr std::string_view tiles_json_key = "tiles";
constexpr std::string_view name_json_key = "name";
constexpr std::string_view zones_json_key = "zones";


#endif  // __LOADER_CONSTANTS_H__
