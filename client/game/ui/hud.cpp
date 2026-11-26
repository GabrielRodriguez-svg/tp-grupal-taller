#include "game/ui/hud.h"

#include <algorithm>
#include <array>
#include <iomanip>
#include <sstream>

#include "window_size.h"

namespace {
// paths
constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
constexpr const char* PANEL_PATH = ASSETS_DIR "/ui/panel.png";
constexpr std::array<const char*, 6> ICON_PATHS = {
        ASSETS_DIR "/items/axe.png",    ASSETS_DIR "/items/pickaxe.png",
        ASSETS_DIR "/items/shovel.png", ASSETS_DIR "/items/sword.png",
        ASSETS_DIR "/items/basket.png", ASSETS_DIR "/items/watering_can.png"};
constexpr const char* MENU_ICON_PATH = ASSETS_DIR "/ui/menu_icon.png";

// clock
constexpr int DAY_START_HOUR = 6;
constexpr int HOURS_PER_DAY = 24;

// colors
constexpr SDL_Color CREAM = {255, 235, 205, 255};
constexpr SDL_Color SLOT_BACKGROUND = {86, 22, 12, 170};
constexpr SDL_Color SLOT_SELECTED = {233, 170, 68, 255};
constexpr SDL_Color BAR_FRAME = {86, 22, 12, 255};
constexpr SDL_Color ENERGY_FILL = {110, 200, 70, 255};

// general
constexpr int MARGIN = 16;
constexpr int FONT_SIZE = 20;
constexpr int PANEL_SLICE = 70;
constexpr int PANEL_BORDER = 14;

// hora y monedas
constexpr int INFO_W = 220;
constexpr int INFO_H = 86;
constexpr int INFO_X = WINDOW_WIDTH - INFO_W - MARGIN;
constexpr int INFO_Y = MARGIN;
constexpr int INFO_FIRST_LINE_Y = INFO_Y + 18;
constexpr int INFO_LINE_HEIGHT = 28;

// energia
constexpr int ENERGY_W = 28;
constexpr int ENERGY_H = 160;
constexpr int ENERGY_BORDER = 4;
constexpr int ENERGY_X = MARGIN;
constexpr int ENERGY_Y = WINDOW_HEIGHT - ENERGY_H - MARGIN;

// barra de objetos
constexpr int ICON_MAX_SIZE = 36;
constexpr int SLOT_SIZE = 56;
constexpr int SLOT_GAP = 4;
constexpr int HOTBAR_PADDING = 12;
constexpr int HOTBAR_W =
        PlayerStatus::SLOT_COUNT * SLOT_SIZE + (PlayerStatus::SLOT_COUNT - 1) * SLOT_GAP;
constexpr int HOTBAR_X = (WINDOW_WIDTH - HOTBAR_W) / 2;
constexpr int HOTBAR_Y = WINDOW_HEIGHT - SLOT_SIZE - MARGIN - HOTBAR_PADDING;
constexpr int ICON_SCALE = 2;
constexpr int ICON_OFFSET = 3;
constexpr int SLOT_NUMBER_FONT_SIZE = 14;
constexpr int SLOT_NUMBER_PADDING_X = 4;
constexpr int SLOT_NUMBER_PADDING_Y = 2;
constexpr int SLOT_NUMBER_BASE = 10;
constexpr int MINUTES_PER_HOUR = 60;

// menu icon
constexpr int MENU_ICON_SIZE = 40;
constexpr int MENU_ICON_X = MARGIN;
constexpr int MENU_ICON_Y = MARGIN;
constexpr int MENU_ICON_HOVER_GROWTH = 6;
}  // namespace

Hud::Hud(SDL2pp::Renderer& renderer):
        renderer(renderer),
        text(renderer, FONT_PATH, FONT_SIZE),
        panel(renderer, PANEL_PATH, PANEL_SLICE, PANEL_BORDER),
        icons(),
        slot_numbers(),
        menu_icon(renderer, MENU_ICON_PATH),
        clock(),
        coins(),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor) {
    icons.reserve(ICON_PATHS.size());
    for (const char* path: ICON_PATHS) {
        icons.emplace_back(renderer, path);
    }

    TextRenderer number_text(renderer, FONT_PATH, SLOT_NUMBER_FONT_SIZE);
    slot_numbers.reserve(PlayerStatus::SLOT_COUNT);
    for (int i = 0; i < PlayerStatus::SLOT_COUNT; ++i) {
        slot_numbers.emplace_back(
                number_text.render(std::to_string((i + 1) % SLOT_NUMBER_BASE), CREAM));
    }
}

void Hud::draw(const PlayerStatus& status) {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    draw_menu_icon();
    draw_info(status);
    draw_energy(status);
    draw_hotbar(status);
}

bool Hud::menu_icon_contains(int x, int y) const {
    return x >= MENU_ICON_X && x < MENU_ICON_X + MENU_ICON_SIZE && y >= MENU_ICON_Y &&
           y < MENU_ICON_Y + MENU_ICON_SIZE;
}

// private methods

std::string Hud::format_clock(int day, int minutes) {
    const int total = DAY_START_HOUR * MINUTES_PER_HOUR + minutes;
    std::ostringstream stream;
    stream << "Día " << day << "  " << std::setfill('0') << std::setw(2)
           << (total / MINUTES_PER_HOUR) % HOURS_PER_DAY << ":" << std::setw(2)
           << total % MINUTES_PER_HOUR;
    return stream.str();
}

void Hud::set_text(Label& label, const std::string& value) {
    if (label.texture && label.value == value) {
        return;
    }
    label.value = value;
    label.texture.emplace(text.render(value, CREAM));
}

void Hud::draw_centered(Label& label, int center_x, int y) {
    const int w = label.texture->GetWidth();
    const int h = label.texture->GetHeight();
    renderer.Copy(*label.texture, SDL2pp::NullOpt, SDL2pp::Rect(center_x - w / 2, y, w, h));
}

void Hud::draw_info(const PlayerStatus& status) {
    set_text(clock, format_clock(status.day, status.minutes));
    set_text(coins, std::to_string(status.coins) + " G");

    panel.draw(SDL2pp::Rect(INFO_X, INFO_Y, INFO_W, INFO_H));
    draw_centered(clock, INFO_X + INFO_W / 2, INFO_FIRST_LINE_Y);
    draw_centered(coins, INFO_X + INFO_W / 2, INFO_FIRST_LINE_Y + INFO_LINE_HEIGHT);
}

void Hud::draw_energy(const PlayerStatus& status) {
    renderer.SetDrawColor(BAR_FRAME.r, BAR_FRAME.g, BAR_FRAME.b, 255);
    renderer.FillRect(SDL2pp::Rect(ENERGY_X, ENERGY_Y, ENERGY_W, ENERGY_H));

    if (status.max_energy <= 0) {
        return;
    }
    const int inner_h = ENERGY_H - 2 * ENERGY_BORDER;
    const int filled = inner_h * status.energy / status.max_energy;
    renderer.SetDrawColor(ENERGY_FILL.r, ENERGY_FILL.g, ENERGY_FILL.b, 255);
    renderer.FillRect(SDL2pp::Rect(ENERGY_X + ENERGY_BORDER,
                                   ENERGY_Y + ENERGY_BORDER + (inner_h - filled),
                                   ENERGY_W - 2 * ENERGY_BORDER, filled));
}

void Hud::draw_hotbar(const PlayerStatus& status) {
    panel.draw(SDL2pp::Rect(HOTBAR_X - HOTBAR_PADDING, HOTBAR_Y - HOTBAR_PADDING + MARGIN / 2,
                            HOTBAR_W + 2 * HOTBAR_PADDING, SLOT_SIZE + 2 * HOTBAR_PADDING));

    for (int i = 0; i < PlayerStatus::SLOT_COUNT; ++i) {
        const SDL2pp::Rect slot_rect(HOTBAR_X + i * (SLOT_SIZE + SLOT_GAP), HOTBAR_Y + MARGIN / 2,
                                     SLOT_SIZE, SLOT_SIZE);

        renderer.SetDrawColor(SLOT_BACKGROUND.r, SLOT_BACKGROUND.g, SLOT_BACKGROUND.b,
                              SLOT_BACKGROUND.a);
        renderer.FillRect(slot_rect);

        if (i == status.selected_slot) {
            renderer.SetDrawColor(SLOT_SELECTED.r, SLOT_SELECTED.g, SLOT_SELECTED.b, 255);
            renderer.DrawRect(slot_rect);
            renderer.DrawRect(SDL2pp::Rect(slot_rect.x + 1, slot_rect.y + 1, slot_rect.w - 2,
                                           slot_rect.h - 2));
        }

        const PlayerStatus::Slot& slot = status.hotbar[static_cast<size_t>(i)];
        if (slot.icon != PlayerStatus::Icon::NONE) {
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

void Hud::draw_menu_icon() {
    renderer.Copy(menu_icon, SDL2pp::NullOpt,
                  SDL2pp::Rect(MENU_ICON_X, MENU_ICON_Y, MENU_ICON_SIZE, MENU_ICON_SIZE));
}

void Hud::update_cursor(int x, int y) {
    SDL_SetCursor(menu_icon_contains(x, y) ? hand_cursor.get() : SDL_GetDefaultCursor());
}
