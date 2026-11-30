#ifndef CLIENT_GAME_ORE_CELLS_H_
#define CLIENT_GAME_ORE_CELLS_H_

#include <cstdint>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

/*
    Dice en qué celda de Ores.png está cada mineral. La usan el mapa y el catálogo de ítems, así
    la hoja y el orden de sus filas se definen en un solo lugar.
*/
class OreCells {
private:
    static SDL2pp::Rect cell_in_row(int row);

public:
    static constexpr const char* SHEET_PATH = ASSETS_DIR "/tiles/Ores.png";

    static std::optional<SDL2pp::Rect> cell_of(uint8_t subtype);
};

#endif  // CLIENT_GAME_ORE_CELLS_H_
