#include "game/ui/clock_panel.h"

#include <algorithm>
#include <cstdio>

#include "window_size.h"

namespace {
constexpr const char* SHEET_PATH = ASSETS_DIR "/ui/clock.png";
constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};
constexpr int FONT_SIZE = 14;

constexpr int SCALE = 2;
constexpr int MARGIN = 10;
constexpr int BODY_W = 72;
constexpr int BODY_H = 59;
constexpr int PANEL_X = WINDOW_WIDTH - BODY_W * SCALE - MARGIN;
constexpr int PANEL_Y = MARGIN;

// barras de texto
constexpr int DAY_BAR_X = 27, DAY_BAR_Y = 5, BAR_W = 39, DAY_BAR_H = 9;
constexpr int TIME_BAR_Y = 28, TIME_BAR_H = 8;

// ventanas del medio: son transparentes en el asset, se rellenan para que no se vea el mapa
constexpr int SLOTS_Y = 16, SLOTS_H = 8;
constexpr SDL_Color SLOTS_COLOR = {30, 20, 15, 255};

// monedas
constexpr int COIN_X = 17, COIN_Y = 48, COIN_CELL_W = 6, COIN_INNER_W = 5, COIN_H = 8;
constexpr std::size_t COIN_CELLS = 8;
constexpr uint32_t MAX_COINS = 99999999;

// aguja
constexpr int HAND_SOURCE_X = 72, HAND_W = 7, HAND_H = 19;
constexpr int DIAL_CENTER_X = 22, DIAL_CENTER_Y = 20;
constexpr double HAND_START_ANGLE = 180.0;
constexpr double HAND_SWEEP = 180.0;
constexpr int DAY_MINUTES = 1200;

// hora
constexpr int FIRST_HOUR = 6;
constexpr int HOURS_PER_DAY = 24;
constexpr int MINUTES_PER_HOUR = 60;
}  // namespace

ClockPanel::ClockPanel(SDL2pp::Renderer& renderer):
        renderer(renderer),
        sheet(renderer, SHEET_PATH),
        text(renderer, FONT_PATH, FONT_SIZE),
        digits(),
        day_text(),
        time_text(),
        shown_day(),
        shown_time() {
    for (char digit = '0'; digit <= '9'; ++digit) {
        digits.push_back(text.render(std::string(1, digit), DARK_BROWN));
    }
}

void ClockPanel::draw(const PlayerStatus& status) {
    renderer.SetDrawColor(SLOTS_COLOR.r, SLOTS_COLOR.g, SLOTS_COLOR.b, SLOTS_COLOR.a);
    renderer.FillRect(place(DAY_BAR_X, SLOTS_Y, BAR_W, SLOTS_H));

    renderer.Copy(sheet, SDL2pp::Rect(0, 0, BODY_W, BODY_H), place(0, 0, BODY_W, BODY_H));
    draw_hand(status.minutes);

    refresh(day_text, shown_day, "Día " + std::to_string(status.day));
    refresh(time_text, shown_time, time_of(status.minutes));
    draw_centered(*day_text, place(DAY_BAR_X, DAY_BAR_Y, BAR_W, DAY_BAR_H));
    draw_centered(*time_text, place(DAY_BAR_X, TIME_BAR_Y, BAR_W, TIME_BAR_H));

    draw_coins(status.coins);
}

// private methods

SDL2pp::Rect ClockPanel::place(int x, int y, int w, int h) {
    return SDL2pp::Rect(PANEL_X + x * SCALE, PANEL_Y + y * SCALE, w * SCALE, h * SCALE);
}

std::string ClockPanel::time_of(int minutes) {
    const int hour = (FIRST_HOUR + minutes / MINUTES_PER_HOUR) % HOURS_PER_DAY;
    char buffer[8];
    std::snprintf(buffer, sizeof(buffer), "%02d:%02d", hour, minutes % MINUTES_PER_HOUR);
    return buffer;
}

void ClockPanel::refresh(std::optional<SDL2pp::Texture>& texture, std::string& shown,
                         const std::string& value) {
    if (texture && shown == value) {
        return;
    }
    shown = value;
    texture = text.render(value, DARK_BROWN);
}

void ClockPanel::draw_centered(SDL2pp::Texture& texture, const SDL2pp::Rect& area) {
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(area.x + (area.w - texture.GetWidth()) / 2,
                               area.y + (area.h - texture.GetHeight()) / 2, texture.GetWidth(),
                               texture.GetHeight()));
}

void ClockPanel::draw_hand(int minutes) {
    const int elapsed = std::clamp(minutes, 0, DAY_MINUTES);
    const double angle = HAND_START_ANGLE + HAND_SWEEP * elapsed / DAY_MINUTES;

    const int pivot_x = HAND_W * SCALE / 2;
    const int pivot_y = HAND_H * SCALE;
    const SDL2pp::Rect target(PANEL_X + DIAL_CENTER_X * SCALE - pivot_x,
                              PANEL_Y + DIAL_CENTER_Y * SCALE - pivot_y, HAND_W * SCALE,
                              HAND_H * SCALE);
    renderer.Copy(sheet, SDL2pp::Rect(HAND_SOURCE_X, 0, HAND_W, HAND_H), target, angle,
                  SDL2pp::Point(pivot_x, pivot_y));
}

void ClockPanel::draw_coins(uint32_t coins) {
    const std::string value = std::to_string(std::min(coins, MAX_COINS));
    const std::size_t first_cell = COIN_CELLS - value.size();
    for (std::size_t i = 0; i < value.size(); ++i) {
        const int cell_x = COIN_X + static_cast<int>(first_cell + i) * COIN_CELL_W;
        draw_centered(digits[static_cast<std::size_t>(value[i] - '0')],
                      place(cell_x, COIN_Y, COIN_INNER_W, COIN_H));
    }
}
