#ifndef CLIENT_GAME_FARMLAND_CELLS_H_
#define CLIENT_GAME_FARMLAND_CELLS_H_

#include <SDL2pp/SDL2pp.hh>

/*
    Elige el recorte de la hoja de tierra arada según el estado de riego y qué vecinos (norte,
    este, sur, oeste) también están arados, para que los bordes de la parcela se unan.
*/
class FarmlandCells {
public:
    static constexpr const char* SHEET_PATH = ASSETS_DIR "/tiles/FarmLand.png";

    struct Neighbors {
        bool north;
        bool east;
        bool south;
        bool west;
    };

private:
    static int index_on_axis(bool before, bool after);

public:
    static SDL2pp::Rect cell_of(bool watered, const Neighbors& neighbors);
};

#endif  // CLIENT_GAME_FARMLAND_CELLS_H_
