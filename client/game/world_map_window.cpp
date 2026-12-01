#include "game/world_map_window.h"

#include <algorithm>
#include <array>

#include "game/game_state.h"
#include "game/tileset_colors.h"
#include "game/zone_renderer.h"

#include "window_size.h"

static constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
static constexpr const char* BACKGROUND_PATH = ASSETS_DIR "/ui/map_parchment.png";

static constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};
static constexpr SDL_Color OVERLAY_COLOR = {0, 0, 0, 150};
static constexpr SDL_Color WHITE = {255, 255, 255, 255};

static const SDL2pp::Rect BACKGROUND_AREA(40, 97, 720, 405);
static const SDL2pp::Rect MAP_AREA(60, 119, 320, 330);
static const SDL2pp::Rect RIGHT_PAGE(420, 119, 320, 330);
static const SDL2pp::Rect PREVIOUS_BUTTON(60, 458, 48, 36);
static const SDL2pp::Rect NEXT_BUTTON(692, 458, 48, 36);

static constexpr int TITLE_FONT_SIZE = 28;
static constexpr int BODY_FONT_SIZE = 18;

static constexpr int PAGE_PADDING = 16;
static constexpr int LIST_TOP = 52;
static constexpr int ROW_HEIGHT = 28;
static constexpr int MARKER_SIZE = 12;
static constexpr int MARKER_GAP = 8;
static constexpr int DOT_SIZE = 8;
static constexpr int DOT_OUTLINE = 2;
static constexpr int INDICATOR_Y = 462;

static constexpr std::array<SDL_Color, 6> PLAYER_COLORS = {{
        {220, 50, 50, 255},
        {50, 90, 220, 255},
        {230, 190, 30, 255},
        {150, 60, 190, 255},
        {240, 130, 30, 255},
        {30, 170, 180, 255},
}};

WorldMapWindow::WorldMapWindow(SDL2pp::Renderer& renderer, const TilesetCatalog& catalog):
        renderer(renderer),
        catalog(catalog),
        title_font(renderer, FONT_PATH, TITLE_FONT_SIZE),
        body_font(renderer, FONT_PATH, BODY_FONT_SIZE),
        background(renderer, BACKGROUND_PATH),
        titles(),
        bodies(),
        opened(false),
        page(0),
        placed_on_own(false) {}

void WorldMapWindow::open() {
    opened = true;
    page = 0;
    placed_on_own = false;
}

void WorldMapWindow::close() { opened = false; }

bool WorldMapWindow::is_open() const { return opened; }

void WorldMapWindow::handle_event(const SDL_Event& event, const ServerOp::WorldMapDTO& world) {
    const std::size_t page_count = pages_of(world).size();
    const bool has_previous = page > 0;
    const bool has_next = page + 1 < page_count;

    switch (event.type) {
        case SDL_KEYDOWN: {
            if (event.key.repeat != 0) {
                break;
            }
            const SDL_Keycode key = event.key.keysym.sym;
            if (key == SDLK_ESCAPE || key == SDLK_m) {
                close();
            } else if ((key == SDLK_LEFT || key == SDLK_a) && has_previous) {
                --page;
            } else if ((key == SDLK_RIGHT || key == SDLK_d) && has_next) {
                ++page;
            }
            break;
        }
        case SDL_MOUSEBUTTONDOWN: {
            if (event.button.button != SDL_BUTTON_LEFT) {
                break;
            }
            const SDL_Point point = {event.button.x, event.button.y};
            if (has_previous && SDL_PointInRect(&point, &PREVIOUS_BUTTON)) {
                --page;
            } else if (has_next && SDL_PointInRect(&point, &NEXT_BUTTON)) {
                ++page;
            }
            break;
        }
        default:
            break;
    }
}

void WorldMapWindow::draw(const ServerOp::WorldMapDTO& world,
                          const std::vector<PlayerOnMap>& players, std::optional<EntityID> own_id) {
    const std::vector<Page> pages = pages_of(world);
    if (pages.empty()) {
        return;
    }
    follow_own_player(pages, players, own_id);
    page = std::min(page, pages.size() - 1);
    const Page& current = pages[page];
    const MapView view = view_of(*current.subzone, MAP_AREA);

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    fill(OVERLAY_COLOR, SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    renderer.Copy(background, SDL2pp::NullOpt, BACKGROUND_AREA);

    draw_terrain(current, view);
    draw_dots(current, view, players, own_id);
    draw_title(current);
    draw_player_list(current, players, own_id);
    draw_controls(pages.size());
}

// private methods

std::vector<WorldMapWindow::Page> WorldMapWindow::pages_of(const ServerOp::WorldMapDTO& world) {
    std::vector<Page> pages;
    for (const ServerOp::ZoneMap& zone: world.all_zones) {
        int level = 1;
        for (const ServerOp::SubzoneMap& subzone: zone.subzones) {
            pages.push_back(Page{&zone, &subzone, level});
            ++level;
        }
    }
    return pages;
}

std::string WorldMapWindow::title_of(const Page& page) {
    std::string title = zone_name(page.zone->type);
    if (page.zone->subzones.size() > 1) {
        title += " - nivel " + std::to_string(page.level);
    }
    return title;
}

const char* WorldMapWindow::zone_name(ZoneType type) {
    switch (type) {
        case ZoneType::FARM:
            return "Granja";
        case ZoneType::HOUSE:
            return "Casa";
        case ZoneType::VILLAGE:
            return "Pueblo";
        case ZoneType::DUNGEON:
            return "Mazmorra";
        case ZoneType::COMUNITY_CENTER:
            return "Centro comunitario";
    }
    return "Zona";
}

WorldMapWindow::MapView WorldMapWindow::view_of(const ServerOp::SubzoneMap& subzone,
                                                const SDL2pp::Rect& area) {
    if (subzone.width == 0 || subzone.height == 0) {
        return MapView{1, area.x, area.y};
    }
    const int tile = std::max(1, std::min(area.w / subzone.width, area.h / subzone.height));
    return MapView{tile, area.x + (area.w - subzone.width * tile) / 2,
                   area.y + (area.h - subzone.height * tile) / 2};
}

SDL_Color WorldMapWindow::color_of_player(EntityID id) {
    return PLAYER_COLORS[id % PLAYER_COLORS.size()];
}

bool WorldMapWindow::is_on_page(const PlayerOnMap& player, const Page& page) {
    return player.zone == page.zone->type && player.subzone == page.subzone->id;
}

void WorldMapWindow::fill(SDL_Color color, const SDL2pp::Rect& area) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(area);
}

SDL2pp::Texture& WorldMapWindow::cached(std::map<std::string, SDL2pp::Texture>& cache,
                                        TextRenderer& font, const std::string& text) {
    auto found = cache.find(text);
    if (found == cache.end()) {
        found = cache.emplace(text, font.render(text, DARK_BROWN)).first;
    }
    return found->second;
}

void WorldMapWindow::draw_text(SDL2pp::Texture& text, int x, int y) {
    renderer.Copy(text, SDL2pp::NullOpt, SDL2pp::Rect(x, y, text.GetWidth(), text.GetHeight()));
}

void WorldMapWindow::follow_own_player(const std::vector<Page>& pages,
                                       const std::vector<PlayerOnMap>& players,
                                       std::optional<EntityID> own_id) {
    if (placed_on_own || !own_id) {
        return;
    }
    for (const PlayerOnMap& player: players) {
        if (player.entity != *own_id) {
            continue;
        }
        for (std::size_t i = 0; i < pages.size(); ++i) {
            if (is_on_page(player, pages[i])) {
                page = i;
                placed_on_own = true;
                return;
            }
        }
    }
}

void WorldMapWindow::draw_terrain(const Page& current, const MapView& view) {
    const int width = current.subzone->width;
    const int height = current.subzone->height;
    const std::size_t tile_count = static_cast<std::size_t>(width) * height;

    for (const LayerInfo& layer: current.subzone->layers) {
        if (layer.tiles.size() != tile_count) {
            continue;
        }
        for (int row = 0; row < height; ++row) {
            for (int col = 0; col < width; ++col) {
                const uint32_t id = layer.tiles[static_cast<std::size_t>(row) * width + col].id;
                const std::string tileset = catalog.tileset_id_of(id);
                if (tileset.empty()) {
                    continue;
                }
                fill(TilesetColors::of(tileset),
                     SDL2pp::Rect(view.x + col * view.tile, view.y + row * view.tile, view.tile,
                                  view.tile));
            }
        }
    }
}

void WorldMapWindow::draw_dots(const Page& current, const MapView& view,
                               const std::vector<PlayerOnMap>& players,
                               std::optional<EntityID> own_id) {
    for (const PlayerOnMap& player: players) {
        if (!is_on_page(player, current)) {
            continue;
        }
        const int pixel_x = GameState::to_pixels(player.x_position);
        const int pixel_y = GameState::to_pixels(player.y_position);
        const int center_x = view.x + pixel_x * view.tile / ZoneRenderer::TILE_SIZE + view.tile / 2;
        const int center_y = view.y + pixel_y * view.tile / ZoneRenderer::TILE_SIZE + view.tile / 2;
        const int half = DOT_SIZE / 2;
        if (own_id && player.entity == *own_id) {
            fill(WHITE, SDL2pp::Rect(center_x - half - DOT_OUTLINE, center_y - half - DOT_OUTLINE,
                                     DOT_SIZE + 2 * DOT_OUTLINE, DOT_SIZE + 2 * DOT_OUTLINE));
        }
        fill(color_of_player(player.entity),
             SDL2pp::Rect(center_x - half, center_y - half, DOT_SIZE, DOT_SIZE));
    }
}

void WorldMapWindow::draw_title(const Page& current) {
    draw_text(cached(titles, title_font, title_of(current)), RIGHT_PAGE.x + PAGE_PADDING,
              RIGHT_PAGE.y + PAGE_PADDING);
}

void WorldMapWindow::draw_player_list(const Page& current, const std::vector<PlayerOnMap>& players,
                                      std::optional<EntityID> own_id) {
    int y = RIGHT_PAGE.y + LIST_TOP;
    for (const PlayerOnMap& player: players) {
        if (!is_on_page(player, current)) {
            continue;
        }
        if (y + ROW_HEIGHT > RIGHT_PAGE.y + RIGHT_PAGE.h) {
            break;
        }
        const bool is_own = own_id && player.entity == *own_id;
        const std::string label = is_own ? player.name + " (vos)" : player.name;
        const int x = RIGHT_PAGE.x + PAGE_PADDING;
        fill(color_of_player(player.entity), SDL2pp::Rect(x, y + 4, MARKER_SIZE, MARKER_SIZE));
        draw_text(cached(bodies, body_font, label), x + MARKER_SIZE + MARKER_GAP, y);
        y += ROW_HEIGHT;
    }
}

void WorldMapWindow::draw_controls(std::size_t page_count) {
    if (page > 0) {
        draw_text(cached(titles, title_font, "<"), PREVIOUS_BUTTON.x, PREVIOUS_BUTTON.y);
    }
    if (page + 1 < page_count) {
        draw_text(cached(titles, title_font, ">"), NEXT_BUTTON.x, NEXT_BUTTON.y);
    }
    SDL2pp::Texture& indicator = cached(
            bodies, body_font, std::to_string(page + 1) + " / " + std::to_string(page_count));
    draw_text(indicator, (WINDOW_WIDTH - indicator.GetWidth()) / 2, INDICATOR_Y);
}
