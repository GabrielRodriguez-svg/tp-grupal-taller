#ifndef CLIENT_GAME_DECORATION_CELLS_H_
#define CLIENT_GAME_DECORATION_CELLS_H_

#include <cstdint>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

/*
    Ubica cada decoración (ItemDecorationType) en la hoja de muebles. Los muebles tienen tamaños
    distintos, por eso cada uno tiene su propio rectángulo y no una grilla uniforme.
*/
class DecorationCells {
public:
    static constexpr const char* SHEET_PATH = ASSETS_DIR "/items/furniture.png";

    static std::optional<SDL2pp::Rect> cell_of(uint8_t subtype);
};

#endif  // CLIENT_GAME_DECORATION_CELLS_H_
