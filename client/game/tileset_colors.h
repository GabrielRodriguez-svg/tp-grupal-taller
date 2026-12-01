#ifndef CLIENT_GAME_TILESET_COLORS_H_
#define CLIENT_GAME_TILESET_COLORS_H_

#include <string>
#include <unordered_map>

#include <SDL2/SDL.h>

/*
    Color plano con el que se representa cada tileset en la miniatura del mundo. Un tileset
    desconocido se pinta en magenta para que el olvido se note.
*/
class TilesetColors {
private:
    static constexpr SDL_Color UNKNOWN = {255, 0, 255, 255};
    static const std::unordered_map<std::string, SDL_Color> COLORS;

public:
    static SDL_Color of(const std::string& tileset_id);
};

#endif  // CLIENT_GAME_TILESET_COLORS_H_
