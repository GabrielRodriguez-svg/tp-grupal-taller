#ifndef CLIENT_ZONE_RENDERER_H_
#define CLIENT_ZONE_RENDERER_H_

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/map/layer_info.h"
#include "common/protocol/game/server_to_client/zone_info.h"
#include "game/camera.h"
#include "game/tile_loader.h"

/*
    Dibuja la zona que envia el servidor.
*/
class ZoneRenderer {
private:
    int width;
    int height;
    std::vector<LayerInfo> layers;

    static SDL_Color color_of(TileType type);
    static bool is_tall(TileType type);
    static bool is_solid(TileType type);
    void draw_tile(SDL2pp::Renderer& renderer, TileLoader& loader, const Camera& camera,
                   const LayerInfo& layer, TileType type, int row, int col) const;
    bool same_type_at(const LayerInfo& layer, TileType type, int col, int row) const;
    unsigned edges_of(const LayerInfo& layer, TileType type, int col, int row) const;

public:
    static constexpr int TILE_SIZE = 40;

    explicit ZoneRenderer(const ServerOp::ZoneInfoDTO& zone);

    int pixel_width() const;
    int pixel_height() const;
    void draw(SDL2pp::Renderer& renderer, TileLoader& loader, const Camera& camera) const;
    bool is_blocked(int pixel_x, int pixel_y) const;
};

#endif  // CLIENT_ZONE_RENDERER_H_
