#ifndef CLIENT_GAME_WORLD_MAP_WINDOW_H_
#define CLIENT_GAME_WORLD_MAP_WINDOW_H_

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/server_to_client/players_on_map.h"
#include "common/protocol/game/server_to_client/world_map.h"
#include "game/tileset_catalog.h"
#include "game/ui/text_renderer.h"

/*
    Libro del mundo: una página por zona con su miniatura y un punto por jugador, y la lista de
   quiénes están ahí.
*/
class WorldMapWindow {
private:
    struct Page {
        const ServerOp::ZoneMap* zone;
        const ServerOp::SubzoneMap* subzone;
        int level;
    };

    struct MapView {
        int tile;
        int x;
        int y;
    };

    SDL2pp::Renderer& renderer;
    const TilesetCatalog& catalog;
    TextRenderer title_font;
    TextRenderer body_font;
    SDL2pp::Texture background;
    std::map<std::string, SDL2pp::Texture> titles;
    std::map<std::string, SDL2pp::Texture> bodies;
    bool opened;
    std::size_t page;
    bool placed_on_own;

    static std::vector<Page> pages_of(const ServerOp::WorldMapDTO& world);
    static std::string title_of(const Page& page);
    static const char* zone_name(ZoneType type);
    static MapView view_of(const ServerOp::SubzoneMap& subzone, const SDL2pp::Rect& area);
    static SDL_Color color_of_player(EntityID id);
    static bool is_on_page(const PlayerOnMap& player, const Page& page);

    void fill(SDL_Color color, const SDL2pp::Rect& area);
    SDL2pp::Texture& cached(std::map<std::string, SDL2pp::Texture>& cache, TextRenderer& font,
                            const std::string& text);
    void draw_text(SDL2pp::Texture& text, int x, int y);
    void follow_own_player(const std::vector<Page>& pages, const std::vector<PlayerOnMap>& players,
                           std::optional<EntityID> own_id);
    void draw_terrain(const Page& current, const MapView& view);
    void draw_dots(const Page& current, const MapView& view,
                   const std::vector<PlayerOnMap>& players, std::optional<EntityID> own_id);
    void draw_title(const Page& current);
    void draw_player_list(const Page& current, const std::vector<PlayerOnMap>& players,
                          std::optional<EntityID> own_id);
    void draw_controls(std::size_t page_count);

public:
    WorldMapWindow(SDL2pp::Renderer& renderer, const TilesetCatalog& catalog);

    void open();
    void close();
    bool is_open() const;
    void handle_event(const SDL_Event& event, const ServerOp::WorldMapDTO& world);
    void draw(const ServerOp::WorldMapDTO& world, const std::vector<PlayerOnMap>& players,
              std::optional<EntityID> own_id);

    WorldMapWindow(const WorldMapWindow&) = delete;
    WorldMapWindow& operator=(const WorldMapWindow&) = delete;
};

#endif  // CLIENT_GAME_WORLD_MAP_WINDOW_H_
