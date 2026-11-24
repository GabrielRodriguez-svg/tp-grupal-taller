#ifndef CLIENT_TILE_LOADER_H_
#define CLIENT_TILE_LOADER_H_

#include <unordered_map>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/map/layer_info.h"

/*
    Carga las hojas de sprites de los tiles y sabe que celdas corresponden a cada TileType.
    Elige una variante segun la posicion del tile.
*/
class TileLoader {
private:
    enum class Sheet { GROUND, WATER, PATH, FENCES, STONES, TREES, DECORATIONS, COUNT };

    struct Cell {
        Sheet sheet;
        int row;
        int col;
        int cells_wide;
        int cells_high;
    };

    static constexpr const char* TILES_SUBDIR = "/tiles/";
    static constexpr const char* SHEET_FILES[] = {
            "SimpleGround.png", "Water.png", "DirtPath.png",         "Fences.png",
            "Stones.png",       "Trees.png", "GroundDecorations.png"};

    std::vector<SDL2pp::Texture> sheets;
    std::unordered_map<TileType, std::vector<Cell>> variants;

    static std::unordered_map<TileType, std::vector<Cell>> build_variants();
    static void add(std::vector<Cell>& list, const Cell& cell, int copies);
    static unsigned mix(int col, int row);
    static Cell water_cell(int col, int row, unsigned edges);

public:
    static constexpr int CELL_SIZE = 16;
    static constexpr unsigned EDGE_NONE = 0;
    static constexpr unsigned EDGE_TOP = 1;
    static constexpr unsigned EDGE_BOTTOM = 2;
    static constexpr unsigned EDGE_LEFT = 4;
    static constexpr unsigned EDGE_RIGHT = 8;

    explicit TileLoader(SDL2pp::Renderer& renderer);

    bool draw(SDL2pp::Renderer& renderer, TileType type, int col, int row, unsigned edges, int x,
              int y, int tile_size);
};

#endif  // CLIENT_TILE_LOADER_H_
