#include "game/tileset_catalog.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

TilesetCatalog::TilesetCatalog(SDL2pp::Renderer& renderer, const std::string& json_path,
                               const std::string& images_root):
        tilesets() {
    std::ifstream file(json_path);
    if (!file) {
        throw std::runtime_error("No se pudo abrir el catálogo de tilesets: " + json_path);
    }
    const nlohmann::json catalog = nlohmann::json::parse(file);

    uint32_t next_gid = FIRST_GID;
    for (const nlohmann::json& entry: catalog.at("tilesets")) {
        const int columns = entry.at("columns").get<int>();
        const uint32_t count = static_cast<uint32_t>(columns * entry.at("rows").get<int>());
        tilesets.push_back(Tileset{
                SDL2pp::Texture(renderer, images_root + "/" + entry.at("image").get<std::string>()),
                entry.at("tileSize").get<int>(), columns, next_gid, count});
        next_gid += count;
    }
}

void TilesetCatalog::draw(SDL2pp::Renderer& renderer, uint16_t gid,
                          const SDL2pp::Rect& dest) const {
    const Tileset& sheet = find(gid);
    const int local = static_cast<int>(gid - sheet.first_gid);
    renderer.Copy(const_cast<SDL2pp::Texture&>(sheet.texture),
                  SDL2pp::Rect((local % sheet.columns) * sheet.tile_size,
                               (local / sheet.columns) * sheet.tile_size, sheet.tile_size,
                               sheet.tile_size),
                  dest);
}

// private methods

const TilesetCatalog::Tileset& TilesetCatalog::find(uint16_t gid) const {
    const auto after = std::upper_bound(
            tilesets.begin(), tilesets.end(), gid,
            [](uint16_t value, const Tileset& sheet) { return value < sheet.first_gid; });
    if (after == tilesets.begin()) {
        throw std::out_of_range("gid de tile inválido (0 es celda vacía)");
    }
    const Tileset& sheet = *(after - 1);
    if (gid >= sheet.first_gid + sheet.tile_count) {
        throw std::out_of_range("gid de tile fuera del catálogo");
    }
    return sheet;
}
