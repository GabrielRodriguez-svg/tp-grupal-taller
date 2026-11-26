#include "game/day_end_overlay.h"

#include <string>

#include "window_size.h"

namespace {
constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
constexpr const char* PANEL_PATH = ASSETS_DIR "/ui/panel.png";
constexpr const char* BUTTON_PATH = ASSETS_DIR "/ui/button.png";
constexpr const char* TITLE_FRAME_PATH = ASSETS_DIR "/ui/title_frame.png";

constexpr SDL_Color WHITE = {255, 255, 255, 255};
constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};

constexpr uint8_t SHADE_ALPHA = 170;
constexpr int TITLE_FRAME_SLICE = 48;
constexpr int TITLE_FRAME_BORDER = 12;
constexpr int TITLE_PADDING_X = 30;
constexpr int TITLE_PADDING_Y = 14;
constexpr int TITLE_FONT_SIZE = 28;
constexpr int BODY_FONT_SIZE = 24;
constexpr int BUTTON_FONT_SIZE = 24;
constexpr int PANEL_SLICE = 70;
constexpr int PANEL_BORDER = 40;
constexpr int PANEL_W = 460;
constexpr int PANEL_H = 300;
constexpr int PANEL_X = (WINDOW_WIDTH - PANEL_W) / 2;
constexpr int PANEL_Y = (WINDOW_HEIGHT - PANEL_H) / 2;
constexpr int TITLE_Y = PANEL_Y + 45;
constexpr int PROGRESS_Y = PANEL_Y + 135;
constexpr int BUTTON_W = 300;
constexpr int BUTTON_H = 80;
constexpr int BUTTON_X = PANEL_X + (PANEL_W - BUTTON_W) / 2;
constexpr int BUTTON_Y = PANEL_Y + 180;
}  // namespace

DayEndOverlay::DayEndOverlay(SDL2pp::Renderer& renderer, AudioPlayer& audio):
        renderer(renderer),
        audio(audio),
        title_text(renderer, FONT_PATH, TITLE_FONT_SIZE),
        body_text(renderer, FONT_PATH, BODY_FONT_SIZE),
        button_text(renderer, FONT_PATH, BUTTON_FONT_SIZE),
        panel(renderer, PANEL_PATH, PANEL_SLICE, PANEL_BORDER),
        title_frame(renderer, TITLE_FRAME_PATH, TITLE_FRAME_SLICE, TITLE_FRAME_BORDER),
        button_image(renderer, BUTTON_PATH),
        button_hover_image(MenuButton::make_hover_image(renderer, BUTTON_PATH)),
        clock_ended_title(title_text.render("¡FIN DEL DÍA!", DARK_BROWN)),
        unconscious_title(title_text.render("¡TODOS DESMAYADOS!", DARK_BROWN)),
        progress(),
        confirm_button(renderer, button_image, button_hover_image,
                       button_text.render("DORMIR", DARK_BROWN),
                       SDL2pp::Rect(BUTTON_X, BUTTON_Y, BUTTON_W, BUTTON_H)),
        reason(DayEndedReason::CLOCK_ENDED),
        shown_confirmed(0),
        shown_total(0),
        opened(false),
        confirmed(false),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor) {}

void DayEndOverlay::open(DayEndedReason ended_reason) {
    opened = true;
    confirmed = false;
    reason = ended_reason;
    progress.reset();
    shown_confirmed = 0;
    shown_total = 0;
    confirm_button.set_enabled(true);
    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    update_hover(x, y);
}

void DayEndOverlay::close() {
    opened = false;
    SDL_SetCursor(SDL_GetDefaultCursor());
}

bool DayEndOverlay::is_open() const { return opened; }

bool DayEndOverlay::handle_event(const SDL_Event& event) {
    if (event.type == SDL_MOUSEMOTION) {
        update_hover(event.motion.x, event.motion.y);
    } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
               !confirmed && confirm_button.contains(event.button.x, event.button.y)) {
        audio.play_click();
        confirmed = true;
        confirm_button.set_enabled(false);
        confirm_button.set_hovered(false);
        SDL_SetCursor(SDL_GetDefaultCursor());
        return true;
    }
    return false;
}

void DayEndOverlay::set_progress(uint8_t confirmed_players, uint8_t total_players) {
    if (total_players == 0 ||
        (progress && confirmed_players == shown_confirmed && total_players == shown_total)) {
        return;
    }
    shown_confirmed = confirmed_players;
    shown_total = total_players;
    progress = body_text.render("Confirmaron " + std::to_string(confirmed_players) + " de " +
                                        std::to_string(total_players),
                                WHITE);
}

void DayEndOverlay::draw() {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, SHADE_ALPHA);
    renderer.FillRect(SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    panel.draw(SDL2pp::Rect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H));
    draw_framed(reason == DayEndedReason::CLOCK_ENDED ? clock_ended_title : unconscious_title,
                TITLE_Y);
    if (progress) {
        draw_centered(*progress, PROGRESS_Y);
    }
    confirm_button.draw();
}

// private methods

void DayEndOverlay::update_hover(int x, int y) {
    const bool over = !confirmed && confirm_button.contains(x, y);
    confirm_button.set_hovered(over);
    SDL_SetCursor(over ? hand_cursor.get() : SDL_GetDefaultCursor());
}

void DayEndOverlay::draw_centered(SDL2pp::Texture& texture, int y) {
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect((WINDOW_WIDTH - texture.GetWidth()) / 2, y, texture.GetWidth(),
                               texture.GetHeight()));
}

void DayEndOverlay::draw_framed(SDL2pp::Texture& text, int y) {
    const int frame_w = text.GetWidth() + 2 * TITLE_PADDING_X;
    const int frame_h = text.GetHeight() + 2 * TITLE_PADDING_Y;
    const int frame_x = (WINDOW_WIDTH - frame_w) / 2;
    title_frame.draw(SDL2pp::Rect(frame_x, y, frame_w, frame_h));
    renderer.Copy(text, SDL2pp::NullOpt,
                  SDL2pp::Rect(frame_x + TITLE_PADDING_X, y + TITLE_PADDING_Y, text.GetWidth(),
                               text.GetHeight()));
}
