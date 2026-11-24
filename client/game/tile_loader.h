#ifndef CLIENT_TILE_LOADER_H_
#define CLIENT_TILE_LOADER_H_

#include <optional>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/map/layer_info.h"

/*
    Carga las hojas de sprites de los tiles y sabe que celda corresponde a cada
    TileType. Existe para que ZoneRenderer no conozca archivos ni coordenadas.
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

    static std::optional<Cell> cell_of(TileType type);

public:
    static constexpr int CELL_SIZE = 16;

    explicit TileLoader(SDL2pp::Renderer& renderer);

    bool draw(SDL2pp::Renderer& renderer, TileType type, int x, int y, int tile_size);
};

#endif  // CLIENT_TILE_LOADER_H_
