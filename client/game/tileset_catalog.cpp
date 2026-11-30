#include "game/tileset_catalog.h"

TilesetCatalog::TilesetCatalog(SDL2pp::Renderer& renderer, const std::string& json_path,
                               const std::string& images_root):
        codec(), textures() {
    codec.load_from_json(json_path);
    for (const TilesetInfo& tileset: codec.tilesets()) {
        textures.emplace(tileset.id, SDL2pp::Texture(renderer, images_root + "/" + tileset.image));
    }
}

void TilesetCatalog::draw(SDL2pp::Renderer& renderer, uint16_t gid,
                          const SDL2pp::Rect& dest) const {
    const DecodedTile tile = codec.decode(gid);
    if (tile.tileset == nullptr) {
        return;  // gid 0: celda vacía, no hay nada que dibujar
    }
    const int size = static_cast<int>(tile.tileset->tile_size);
    const SDL2pp::Rect source(static_cast<int>(tile.x) * size, static_cast<int>(tile.y) * size,
                              size, size);
    renderer.Copy(const_cast<SDL2pp::Texture&>(textures.at(tile.tileset->id)), source, dest);
}
