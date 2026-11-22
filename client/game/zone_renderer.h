#ifndef CLIENT_ZONE_RENDERER_H_
#define CLIENT_ZONE_RENDERER_H_

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/map/layer_info.h"
#include "common/protocol/game/server_to_client/zone_info.h"
#include "game/camera.h"

/*
    Dibuja la zona que envia el servidor.
*/
class ZoneRenderer {
private:
    int width;
    int height;
    std::vector<LayerInfo> layers;

    static SDL_Color color_of(TileType type);

public:
    static constexpr int TILE_SIZE = 48;

    explicit ZoneRenderer(const ServerOp::ZoneInfoDTO& zone);

    int pixel_width() const;
    int pixel_height() const;
    void draw(SDL2pp::Renderer& renderer, const Camera& camera) const;
};

#endif  // CLIENT_ZONE_RENDERER_H_
