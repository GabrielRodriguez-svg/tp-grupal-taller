#include "game/tileset_colors.h"

const std::unordered_map<std::string, SDL_Color> TilesetColors::COLORS = {
        {"ground", {90, 160, 60, 255}},
        {"farm_land", {120, 85, 50, 255}},
        {"dirt_path", {190, 160, 110, 255}},
        {"water", {60, 120, 200, 255}},
        {"bridges", {150, 110, 70, 255}},
        {"borders", {90, 160, 60, 255}},
        {"corners", {90, 160, 60, 255}},
        {"stones", {130, 130, 135, 255}},
        {"ground_decorations", {110, 175, 80, 255}},
        {"trees", {40, 110, 45, 255}},
        {"big_tree", {40, 110, 45, 255}},
        {"fences", {150, 110, 70, 255}},
        {"farm_small_props", {170, 130, 80, 255}},
        {"farm_medium_props", {170, 130, 80, 255}},
        {"farm_big_props", {170, 130, 80, 255}},
        {"cabins", {170, 100, 70, 255}},
        {"dungeon_terrain", {70, 65, 75, 255}},
        {"dungeon_walls", {45, 40, 50, 255}},
        {"dungeon_entrances", {200, 180, 90, 255}},
        {"dungeon_chests", {200, 160, 60, 255}},
        {"dungeon_open_chests", {200, 160, 60, 255}},
        {"dungeon_props", {100, 90, 100, 255}},
        {"dungeon_traps", {180, 60, 60, 255}},
        {"dungeon_big_ores", {120, 140, 170, 255}},
        {"dungeon_small_ores", {120, 140, 170, 255}},
        {"house_walls", {170, 100, 70, 255}},
        {"house_terrain", {200, 170, 120, 255}},
        {"house_interior_doors", {150, 100, 60, 255}},
        {"house_interior_small_props", {190, 150, 100, 255}},
        {"house_interior_big_props", {190, 150, 100, 255}},
        {"town_terrain", {90, 160, 60, 255}},
        {"town_grass_borders", {90, 160, 60, 255}},
        {"town_grass_corners", {90, 160, 60, 255}},
        {"town_bridges", {150, 110, 70, 255}},
        {"town_props", {170, 130, 80, 255}},
        {"town_buildings", {170, 100, 70, 255}},
        {"town_interior_terrain", {200, 170, 120, 255}},
        {"town_interior_walls", {170, 100, 70, 255}},
        {"town_interior_props", {190, 150, 100, 255}},
        {"dungeon_terrain_borders", {70, 65, 75, 255}},
        {"dungeon_terrain_corners", {70, 65, 75, 255}},
        {"map_borders", {20, 20, 25, 255}},
};

SDL_Color TilesetColors::of(const std::string& tileset_id) {
    const auto found = COLORS.find(tileset_id);
    if (found == COLORS.end()) {
        return UNKNOWN;
    }
    return found->second;
}
