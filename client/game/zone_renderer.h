#ifndef CLIENT_ZONE_RENDERER_H_
#define CLIENT_ZONE_RENDERER_H_

#include <cstdint>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/map/layer_info.h"
#include "common/protocol/game/server_to_client/zone_info.h"
#include "game/camera.h"
#include "game/draw_queue.h"
#include "game/tileset_catalog.h"

/*
    Dibuja la zona que envía el servidor.
*/
class ZoneRenderer {
private:
    struct TileRange {
        int first_col;
        int first_row;
        int last_col;
        int last_row;
    };

    int width;
    int height;
    std::vector<LayerInfo> layers;

    static bool is_ground(LayerType type);
    uint32_t id_at(const LayerInfo& layer, int col, int row) const;
    void draw_tile(SDL2pp::Renderer& renderer, const TilesetCatalog& catalog, const Camera& camera,
                   uint32_t id, int col, int row) const;
    TileRange visible_range(const Camera& camera) const;

public:
    static constexpr int TILE_SIZE = 40;

    explicit ZoneRenderer(const ZoneInfoDTO& zone);

    int pixel_width() const;
    int pixel_height() const;
    void draw(SDL2pp::Renderer& renderer, const TilesetCatalog& catalog,
              const Camera& camera) const;
    void enqueue_structures(SDL2pp::Renderer& renderer, const TilesetCatalog& catalog,
                            const Camera& camera, DrawQueue& queue) const;
};

#endif  // CLIENT_ZONE_RENDERER_H_
