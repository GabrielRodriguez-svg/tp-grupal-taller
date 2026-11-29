#include "game/game_completed_screen.h"

#include <algorithm>

#include "window_size.h"

static constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
static constexpr const char* PANEL_PATH = ASSETS_DIR "/ui/panel.png";
static constexpr const char* BUTTON_PATH = ASSETS_DIR "/ui/button.png";
static constexpr const char* TITLE_FRAME_PATH = ASSETS_DIR "/ui/title_frame.png";
static constexpr const char* FLOWER_PATHS[] = {
        ASSETS_DIR "/ui/bloom/bloom_red.png",
        ASSETS_DIR "/ui/bloom/bloom_orange.png",
        ASSETS_DIR "/ui/bloom/bloom_green.png",
        ASSETS_DIR "/ui/bloom/bloom_cyan.png",
};

static constexpr SDL_Color WHITE = {255, 255, 255, 255};
static constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};

static constexpr uint8_t SHADE_ALPHA = 170;
static constexpr int TITLE_FRAME_SLICE = 48;
static constexpr int TITLE_FRAME_BORDER = 12;
static constexpr int TITLE_PADDING_X = 30;
static constexpr int TITLE_PADDING_Y = 14;
static constexpr int TITLE_FONT_SIZE = 30;
static constexpr int BODY_FONT_SIZE = 24;
static constexpr int BUTTON_FONT_SIZE = 24;
static constexpr int PANEL_SLICE = 70;
static constexpr int PANEL_BORDER = 40;
static constexpr int PANEL_W = 600;
static constexpr int PANEL_H = 440;
static constexpr int PANEL_X = (WINDOW_WIDTH - PANEL_W) / 2;
static constexpr int PANEL_Y = (WINDOW_HEIGHT - PANEL_H) / 2;
static constexpr int TITLE_Y = PANEL_Y + 45;
static constexpr int FIRST_LINE_Y = PANEL_Y + 130;
static constexpr int SECOND_LINE_Y = PANEL_Y + 165;
static constexpr int FLOWERS_Y = PANEL_Y + 220;
static constexpr int BUTTON_W = 280;
static constexpr int BUTTON_H = 70;
static constexpr int BUTTON_X = PANEL_X + (PANEL_W - BUTTON_W) / 2;
static constexpr int BUTTON_Y = PANEL_Y + 320;

static constexpr int FLOWER_SOURCE = 16;
static constexpr int FLOWER_FRAMES = 16;
static constexpr int FLOWER_LOOP_START = 9;
static constexpr int FLOWER_SIZE = 64;
static constexpr int FLOWER_GAP = 40;
static constexpr int FRAME_DURATION_MS = 120;
static constexpr int FLOWER_DELAY_STEPS = 3;

GameCompletedScreen::GameCompletedScreen(SDL2pp::Renderer& renderer, AudioPlayer& audio):
        renderer(renderer),
        audio(audio),
        title_text(renderer, FONT_PATH, TITLE_FONT_SIZE),
        body_text(renderer, FONT_PATH, BODY_FONT_SIZE),
        button_text(renderer, FONT_PATH, BUTTON_FONT_SIZE),
        panel(renderer, PANEL_PATH, PANEL_SLICE, PANEL_BORDER),
        title_frame(renderer, TITLE_FRAME_PATH, TITLE_FRAME_SLICE, TITLE_FRAME_BORDER),
        button_image(renderer, BUTTON_PATH),
        button_hover_image(MenuButton::make_hover_image(renderer, BUTTON_PATH)),
        title(title_text.render("¡FELICITACIONES!", DARK_BROWN)),
        first_line(body_text.render("¡Completaron el centro comunitario!", WHITE)),
        second_line(body_text.render("Terminaste el juego.", WHITE)),
        flowers(),
        continue_button(renderer, button_image, button_hover_image,
                        button_text.render("CONTINUAR", DARK_BROWN),
                        SDL2pp::Rect(BUTTON_X, BUTTON_Y, BUTTON_W, BUTTON_H)),
        opened_at(),
        opened(false),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor) {
    flowers.reserve(std::size(FLOWER_PATHS));
    for (const char* path: FLOWER_PATHS) {
        flowers.emplace_back(renderer, path);
    }
}

void GameCompletedScreen::open() {
    opened = true;
    opened_at = Clock::now();
    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    update_hover(x, y);
}

void GameCompletedScreen::close() {
    opened = false;
    SDL_SetCursor(SDL_GetDefaultCursor());
}

bool GameCompletedScreen::is_open() const { return opened; }

bool GameCompletedScreen::handle_event(const SDL_Event& event) {
    if (event.type == SDL_MOUSEMOTION) {
        update_hover(event.motion.x, event.motion.y);
    } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
               continue_button.contains(event.button.x, event.button.y)) {
        audio.play_click();
        return true;
    }
    return false;
}

void GameCompletedScreen::draw() {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, SHADE_ALPHA);
    renderer.FillRect(SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    panel.draw(SDL2pp::Rect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H));
    draw_title();
    draw_centered(first_line, FIRST_LINE_Y);
    draw_centered(second_line, SECOND_LINE_Y);
    draw_flowers();
    continue_button.draw();
}

// private methods

int GameCompletedScreen::flower_frame(int flower_index) const {
    const auto elapsed = Clock::now() - opened_at;
    const int elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
    const int step =
            std::max(0, elapsed_ms / FRAME_DURATION_MS - flower_index * FLOWER_DELAY_STEPS);

    if (step < FLOWER_FRAMES) {
        return step;
    }
    return FLOWER_LOOP_START + (step - FLOWER_FRAMES) % (FLOWER_FRAMES - FLOWER_LOOP_START);
}

void GameCompletedScreen::update_hover(int x, int y) {
    const bool over = continue_button.contains(x, y);
    continue_button.set_hovered(over);
    SDL_SetCursor(over ? hand_cursor.get() : SDL_GetDefaultCursor());
}

void GameCompletedScreen::draw_centered(SDL2pp::Texture& texture, int y) {
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect((WINDOW_WIDTH - texture.GetWidth()) / 2, y, texture.GetWidth(),
                               texture.GetHeight()));
}

void GameCompletedScreen::draw_title() {
    const int frame_w = title.GetWidth() + 2 * TITLE_PADDING_X;
    const int frame_h = title.GetHeight() + 2 * TITLE_PADDING_Y;
    const int frame_x = (WINDOW_WIDTH - frame_w) / 2;
    title_frame.draw(SDL2pp::Rect(frame_x, TITLE_Y, frame_w, frame_h));
    renderer.Copy(title, SDL2pp::NullOpt,
                  SDL2pp::Rect(frame_x + TITLE_PADDING_X, TITLE_Y + TITLE_PADDING_Y,
                               title.GetWidth(), title.GetHeight()));
}

void GameCompletedScreen::draw_flowers() {
    const int count = static_cast<int>(flowers.size());
    const int row_width = count * FLOWER_SIZE + (count - 1) * FLOWER_GAP;
    const int row_x = (WINDOW_WIDTH - row_width) / 2;

    for (int i = 0; i < count; ++i) {
        const SDL2pp::Rect source(flower_frame(i) * FLOWER_SOURCE, 0, FLOWER_SOURCE, FLOWER_SOURCE);
        const SDL2pp::Rect target(row_x + i * (FLOWER_SIZE + FLOWER_GAP), FLOWERS_Y, FLOWER_SIZE,
                                  FLOWER_SIZE);
        renderer.Copy(flowers[i], source, target);
    }
}
