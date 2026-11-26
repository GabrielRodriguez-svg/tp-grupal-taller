#include <cstdint>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

/*
    Catálogo de hojas de sprites del mapa: lee tilesets.json y dibuja la celda que corresponde a un
    id global de tile.
*/
class TilesetCatalog {
private:
    struct Tileset {
        SDL2pp::Texture texture;
        int tile_size;
        int columns;
        uint32_t first_gid;
        uint32_t tile_count;
    };

    static constexpr uint32_t FIRST_GID = 1;

    std::vector<Tileset> tilesets;

    const Tileset& find(uint16_t gid) const;

public:
    TilesetCatalog(SDL2pp::Renderer& renderer, const std::string& json_path,
                   const std::string& images_root);

    void draw(SDL2pp::Renderer& renderer, uint16_t gid, const SDL2pp::Rect& dest) const;

    TilesetCatalog(const TilesetCatalog&) = delete;
    TilesetCatalog& operator=(const TilesetCatalog&) = delete;
};
