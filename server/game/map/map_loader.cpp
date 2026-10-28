#include "map_loader.h"

#include <cstdint>
#include <string_view>

#include "error/json_error.h"

#include "game_map.h"

constexpr std::string_view ground_id = "ground";
constexpr std::string_view structures_id = "structures";
constexpr std::string_view objects_id = "objects";
constexpr std::string_view width = "width";
constexpr std::string_view height = "height";


MapLoader::MapLoader(JsonManager& manager): manager(manager) {}
