#include "game/ui/hud.h"

#include <algorithm>
#include <array>
#include <string>

#include "window_size.h"

namespace {
// paths
constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
constexpr const char* HOTBAR_PATH = ASSETS_DIR "/ui/hotbar.png";
constexpr const char* BARS_PATH = ASSETS_DIR "/ui/bars.png";
constexpr std::array<const char*, 6> ICON_PATHS = {
        ASSETS_DIR "/items/axe.png",    ASSETS_DIR "/items/pickaxe.png",
        ASSETS_DIR "/items/shovel.png", ASSETS_DIR "/items/sword.png",
        ASSETS_DIR "/items/basket.png", ASSETS_DIR "/items/watering_can.png"};

// colors
constexpr SDL_Color SLOT_NUMBER_COLOR = {86, 22, 12, 255};
constexpr SDL_Color SLOT_SELECTED = {200, 30, 30, 255};

// general
constexpr int MARGIN = 16;

// barras
constexpr int BAR_W = 36;
constexpr int BARS_GAP = 6;
constexpr int INNER_X = 9;
constexpr int INNER_W = 18;
constexpr int HEALTH_COLUMN = 0;
constexpr int HEALTH_SRC_Y = 50;
constexpr int HEALTH_H = 165;
constexpr int HEALTH_INNER_Y = 42;
constexpr int HEALTH_INNER_H = 117;
constexpr int ENERGY_COLUMN = 2;
constexpr int ENERGY_SRC_Y = 0;
constexpr int ENERGY_H = 215;
constexpr int ENERGY_INNER_Y = 42;
constexpr int ENERGY_INNER_H = 167;
constexpr int ENERGY_X = WINDOW_WIDTH - MARGIN - BAR_W;
constexpr int HEALTH_X = ENERGY_X - BARS_GAP - BAR_W;

// barra de objetos
constexpr int HOTBAR_W = 456;
constexpr int HOTBAR_H = 72;
constexpr int HOTBAR_X = (WINDOW_WIDTH - HOTBAR_W) / 2;
constexpr int HOTBAR_Y = WINDOW_HEIGHT - HOTBAR_H - MARGIN;
constexpr int SLOTS_OFFSET_X = 12;
constexpr int SLOTS_OFFSET_Y = 12;
constexpr int SLOT_SIZE = 48;
constexpr int ICON_MAX_SIZE = 36;
constexpr int ICON_SCALE = 2;
constexpr int ICON_OFFSET = 0;
constexpr int SLOT_NUMBER_FONT_SIZE = 14;
constexpr int SLOT_NUMBER_PADDING_X = 5;
constexpr int SLOT_NUMBER_PADDING_Y = 3;
constexpr int SLOT_NUMBER_BASE = 10;
}  // namespace

Hud::Hud(SDL2pp::Renderer& renderer):
        renderer(renderer),
        hotbar_sprite(renderer, HOTBAR_PATH),
        bars_sprite(renderer, BARS_PATH),
        icons(),
        slot_numbers(),
        clock(renderer) {
    icons.reserve(ICON_PATHS.size());
    for (const char* path: ICON_PATHS) {
        icons.emplace_back(renderer, path);
    }

    TextRenderer number_text(renderer, FONT_PATH, SLOT_NUMBER_FONT_SIZE);
    slot_numbers.reserve(Inventory::HOTBAR_SLOTS);
    for (int i = 0; i < Inventory::HOTBAR_SLOTS; ++i) {
        slot_numbers.emplace_back(
                number_text.render(std::to_string((i + 1) % SLOT_NUMBER_BASE), SLOT_NUMBER_COLOR));
    }
}

void Hud::draw(const PlayerStatus& status, const Inventory& inventory) {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    clock.draw(status);
    draw_bars(status);
    draw_hotbar(inventory);
}

// private methods

void Hud::draw_bar(int column, int src_y, int height, int inner_y, int inner_h, int value,
                   int max_value, int x) {
    const int y = WINDOW_HEIGHT - MARGIN - height;
    renderer.Copy(bars_sprite, SDL2pp::Rect(column * BAR_W, src_y, BAR_W, height),
                  SDL2pp::Point(x, y));

    if (max_value <= 0) {
        return;
    }
    const int filled = inner_h * std::clamp(value, 0, max_value) / max_value;
    if (filled == 0) {
        return;
    }
    const int top = inner_y + inner_h - filled;
    renderer.Copy(bars_sprite,
                  SDL2pp::Rect((column + 1) * BAR_W + INNER_X, src_y + top, INNER_W, filled),
                  SDL2pp::Point(x + INNER_X, y + top));
}

void Hud::draw_bars(const PlayerStatus& status) {
    draw_bar(HEALTH_COLUMN, HEALTH_SRC_Y, HEALTH_H, HEALTH_INNER_Y, HEALTH_INNER_H, status.health,
             status.max_health, HEALTH_X);
    draw_bar(ENERGY_COLUMN, ENERGY_SRC_Y, ENERGY_H, ENERGY_INNER_Y, ENERGY_INNER_H, status.energy,
             status.max_energy, ENERGY_X);
}

void Hud::draw_hotbar(const Inventory& inventory) {
    renderer.Copy(hotbar_sprite, SDL2pp::NullOpt, SDL2pp::Point(HOTBAR_X, HOTBAR_Y));

    for (int i = 0; i < Inventory::HOTBAR_SLOTS; ++i) {
        const SDL2pp::Rect slot_rect(HOTBAR_X + SLOTS_OFFSET_X + i * SLOT_SIZE,
                                     HOTBAR_Y + SLOTS_OFFSET_Y, SLOT_SIZE, SLOT_SIZE);

        if (i == inventory.selected_slot()) {
            renderer.SetDrawColor(SLOT_SELECTED.r, SLOT_SELECTED.g, SLOT_SELECTED.b, 255);
            renderer.DrawRect(slot_rect);
            renderer.DrawRect(SDL2pp::Rect(slot_rect.x + 1, slot_rect.y + 1, slot_rect.w - 2,
                                           slot_rect.h - 2));
        }

        const Inventory::Slot slot = inventory.slot(i);
        if (slot.icon != Inventory::Icon::NONE) {
            SDL2pp::Texture& icon = icons[static_cast<size_t>(slot.icon) - 1];
            const int longest_side = std::max(icon.GetWidth(), icon.GetHeight());
            const int target_side = std::min(longest_side * ICON_SCALE, ICON_MAX_SIZE);
            const int w = icon.GetWidth() * target_side / longest_side;
            const int h = icon.GetHeight() * target_side / longest_side;
            renderer.Copy(icon, SDL2pp::NullOpt,
                          SDL2pp::Rect(slot_rect.x + (SLOT_SIZE - w) / 2 + ICON_OFFSET,
                                       slot_rect.y + (SLOT_SIZE - h) / 2 + ICON_OFFSET, w, h));
        }

        SDL2pp::Texture& number = slot_numbers[static_cast<size_t>(i)];
        renderer.Copy(number, SDL2pp::NullOpt,
                      SDL2pp::Rect(slot_rect.x + SLOT_NUMBER_PADDING_X,
                                   slot_rect.y + SLOT_NUMBER_PADDING_Y, number.GetWidth(),
                                   number.GetHeight()));
    }
}
