#ifndef CLIENT_GAME_HOUSE_FINDER_H_
#define CLIENT_GAME_HOUSE_FINDER_H_

#include <vector>

#include "common/map/layer_info.h"

/*
    Rectángulo de tiles que ocupa una casa: primera columna y fila, y cuántas columnas y filas
    abarca.
*/
struct HouseArea {
    int col;
    int row;
    int cols;
    int rows;
};

class HouseFinder {
private:
    struct Position {
        int col;
        int row;
    };

    struct Group {
        HouseArea area;
        bool has_roof;
    };

    static constexpr Position NEIGHBORS[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

    static Group explore(const LayerInfo& layer, int width, int height, const Position& start,
                         std::vector<bool>& visited);

public:
    static bool is_house_part(TileType type);
    static std::vector<HouseArea> find(const std::vector<LayerInfo>& layers, int width, int height);
};

#endif  // CLIENT_GAME_HOUSE_FINDER_H_
