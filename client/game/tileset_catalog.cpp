#include "game/tileset_catalog.h"

#include <algorithm>

TilesetCatalog::TilesetCatalog(SDL2pp::Renderer& renderer, const std::string& json_path,
                               const std::string& images_root):
        codec(), textures() {
    codec.load_from_json(json_path);
    for (const TilesetInfo& tileset: codec.tilesets()) {
        textures.emplace(tileset.id, SDL2pp::Texture(renderer, images_root + "/" + tileset.image));
    }
}

void TilesetCatalog::draw(SDL2pp::Renderer& renderer, uint32_t id, const SDL2pp::Rect& dest) const {
    const DecodedTile tile = codec.decode(id);
    if (tile.tileset == nullptr) {
        return;
    }
    const int size = static_cast<int>(tile.tileset->tile_size);
    const SDL2pp::Rect source(static_cast<int>(tile.x) * size, static_cast<int>(tile.y) * size,
                              size, size);
    renderer.Copy(const_cast<SDL2pp::Texture&>(textures.at(tile.tileset->id)), source, dest);
}

std::string TilesetCatalog::tileset_id_of(uint32_t id) const {
    const DecodedTile tile = codec.decode(id);
    if (tile.tileset == nullptr) {
        return "";
    }
    return tile.tileset->id;
}

bool TilesetCatalog::is_tall(uint32_t id) const {
    const DecodedTile tile = codec.decode(id);
    if (tile.tileset == nullptr) {
        return false;
    }
    return std::any_of(std::begin(TALL_TILESETS), std::end(TALL_TILESETS),
                       [&tile](const char* name) { return tile.tileset->id == name; });
}
