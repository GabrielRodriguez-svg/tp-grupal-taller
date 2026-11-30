#ifndef CLIENT_DYNAMIC_TILE_RENDERER_H_
#define CLIENT_DYNAMIC_TILE_RENDERER_H_

#include <cstdint>
#include <map>
#include <utility>

#include <SDL2pp/SDL2pp.hh>

#include "common/map/tile_info.h"
#include "game/camera.h"

using Tiles = std::map<std::pair<uint16_t, uint16_t>, TileRuntimeInfo>;

/*
    Dibuja encima del suelo lo que el servidor modifica en runtime: tierra arada, plantas,
    minerales, decoraciones y cofres.
*/
class DynamicTileRenderer {
private:
    SDL2pp::Texture crops;
    SDL2pp::Texture ores;
    SDL2pp::Texture chest;
    SDL2pp::Texture furniture;
    SDL2pp::Texture farmland;
    SDL2pp::Texture needs_water;

    static void fill(SDL2pp::Renderer& renderer, SDL_Color color, const SDL2pp::Rect& area);
    static int crop_column_of(const TileRuntimeInfo& tile);
    static bool is_visible(const SDL2pp::Rect& cell, const Camera& camera);
    static bool is_tilled_at(const Tiles& tiles, int x, int y);

    void draw_soil(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                   const SDL2pp::Rect& cell);
    void draw_plant(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                    const SDL2pp::Rect& cell);
    void draw_ore(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                  const SDL2pp::Rect& cell);
    void draw_chest(SDL2pp::Renderer& renderer, const SDL2pp::Rect& cell);
    void draw_decoration(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                         const SDL2pp::Rect& cell);
    void draw_soil(SDL2pp::Renderer& renderer, const Tiles& tiles, const TileRuntimeInfo& tile,
                   const SDL2pp::Rect& cell);
    void draw_content(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                      const SDL2pp::Rect& cell);

public:
    explicit DynamicTileRenderer(SDL2pp::Renderer& renderer);

    void draw(SDL2pp::Renderer& renderer, const Tiles& tiles, const Camera& camera);
};

#endif  // CLIENT_DYNAMIC_TILE_RENDERER_H_
