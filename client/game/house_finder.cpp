#include "game/house_finder.h"

#include <algorithm>

bool HouseFinder::is_house_part(TileType type) {
    return type == TileType::HOUSE_ROOF || type == TileType::HOUSE_WALL ||
           type == TileType::HOUSE_DOOR;
}

std::vector<HouseArea> HouseFinder::find(const std::vector<LayerInfo>& layers, int width,
                                         int height) {
    std::vector<HouseArea> houses;
    for (const LayerInfo& layer: layers) {
        std::vector<bool> visited(static_cast<size_t>(width) * height, false);
        for (int row = 0; row < height; ++row) {
            for (int col = 0; col < width; ++col) {
                const size_t index = static_cast<size_t>(row) * width + col;
                if (visited[index] || !is_house_part(layer.tiles[index].type)) {
                    continue;
                }
                const Group group = explore(layer, width, height, Position{col, row}, visited);
                if (group.has_roof) {
                    houses.push_back(group.area);
                }
            }
        }
    }
    return houses;
}

// private methods

HouseFinder::Group HouseFinder::explore(const LayerInfo& layer, int width, int height,
                                        const Position& start, std::vector<bool>& visited) {
    int min_col = start.col;
    int max_col = start.col;
    int min_row = start.row;
    int max_row = start.row;
    bool has_roof = false;

    std::vector<Position> pending{start};
    visited[static_cast<size_t>(start.row) * width + start.col] = true;

    while (!pending.empty()) {
        const Position current = pending.back();
        pending.pop_back();

        const size_t current_index = static_cast<size_t>(current.row) * width + current.col;
        has_roof = has_roof || layer.tiles[current_index].type == TileType::HOUSE_ROOF;
        min_col = std::min(min_col, current.col);
        max_col = std::max(max_col, current.col);
        min_row = std::min(min_row, current.row);
        max_row = std::max(max_row, current.row);

        for (const Position& step: NEIGHBORS) {
            const Position next{current.col + step.col, current.row + step.row};
            if (next.col < 0 || next.col >= width || next.row < 0 || next.row >= height) {
                continue;
            }
            const size_t next_index = static_cast<size_t>(next.row) * width + next.col;
            if (visited[next_index] || !is_house_part(layer.tiles[next_index].type)) {
                continue;
            }
            visited[next_index] = true;
            pending.push_back(next);
        }
    }

    return Group{HouseArea{min_col, min_row, max_col - min_col + 1, max_row - min_row + 1},
                 has_roof};
}
