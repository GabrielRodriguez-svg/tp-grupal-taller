#ifndef CLIENT_GAME_TILESET_CATALOG_H_
#define CLIENT_GAME_TILESET_CATALOG_H_

#include <cstdint>
#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "common/tile_codec.h"

/*
    Carga la imagen de cada tileset y dibuja la celda que corresponde a un gid. La numeración de
   gids la resuelve TileCodec, que comparte con el servidor.
*/
class TilesetCatalog {
private:
    static constexpr const char* TALL_TILESETS[] = {"trees", "big_tree"};

    TileCodec codec;
    std::unordered_map<std::string, SDL2pp::Texture> textures;

public:
    TilesetCatalog(SDL2pp::Renderer& renderer, const std::string& json_path,
                   const std::string& images_root);

    void draw(SDL2pp::Renderer& renderer, uint32_t id, const SDL2pp::Rect& dest) const;
    bool is_tall(uint32_t id) const;
    std::string tileset_id_of(uint32_t id) const;

    TilesetCatalog(const TilesetCatalog&) = delete;
    TilesetCatalog& operator=(const TilesetCatalog&) = delete;
};

#endif  // CLIENT_GAME_TILESET_CATALOG_H_
