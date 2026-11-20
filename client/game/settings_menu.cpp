#include "game/settings_menu.h"

#include <algorithm>
#include <array>

#include "window_size.h"

namespace {
// paths
constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
constexpr const char* PANEL_PATH = ASSETS_DIR "/ui/panel.png";
constexpr const char* BUTTON_PATH = ASSETS_DIR "/ui/button.png";
constexpr const char* TITLE_FRAME_PATH = ASSETS_DIR "/ui/title_frame.png";

// colors
constexpr SDL_Color TEXT_COLOR = {255, 235, 205, 255};
constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};

// sizes and titles
constexpr int FONT_SIZE = 24;
constexpr int PANEL_SLICE = 70;
constexpr int PANEL_BORDER = 40;
constexpr int PANEL_W = 560;
constexpr int PANEL_H = 660;
constexpr int PANEL_X = (WINDOW_SIZE - PANEL_W) / 2;
constexpr int PANEL_Y = (WINDOW_SIZE - PANEL_H) / 2;
constexpr int TITLE_FONT_SIZE = 36;
constexpr int TITLE_FRAME_SLICE = 48;
constexpr int TITLE_FRAME_BORDER = 12;
constexpr int TITLE_Y = PANEL_Y + 50;
constexpr int TITLE_PADDING_X = 40;
constexpr int TITLE_PADDING_Y = 14;
constexpr int CONTENT_W = 360;
constexpr int CONTENT_X = PANEL_X + (PANEL_W - CONTENT_W) / 2;

// sliders
constexpr int MUSIC_SLIDER_Y = PANEL_Y + 170;
constexpr int EFFECTS_SLIDER_Y = PANEL_Y + 270;
constexpr int SLIDER_H = 28;
constexpr int TRACK_H = 10;
constexpr int TRACK_BORDER = 3;
constexpr int HANDLE_W = 14;
constexpr int HANDLE_H = 24;
constexpr int HANDLE_BORDER = 2;
constexpr int MAX_PERCENT = 100;
constexpr uint8_t OVERLAY_ALPHA = 150;

// buttons
constexpr int BUTTON_FONT_SIZE = 18;
constexpr uint8_t HOVER_GLOW = 60;
constexpr int BUTTON_IMAGE_W = 544;
constexpr int BUTTON_IMAGE_H = 200;
constexpr int BUTTONS_Y = PANEL_Y + 320;
constexpr int BUTTON_W = 260;
constexpr int BUTTON_H = BUTTON_W * BUTTON_IMAGE_H / BUTTON_IMAGE_W;  // 117
constexpr int BUTTON_X = PANEL_X + (PANEL_W - BUTTON_W) / 2;
constexpr int BUTTON_SPACING = 0;

struct ButtonSpec {
    const char* text;
    SettingsMenu::Action action;
};

constexpr std::array<ButtonSpec, 3> BUTTON_SPECS = {{
        {"CÓDIGO MULTIPLAYER", SettingsMenu::Action::REQUEST_MULTIPLAYER_CODE},
        {"VOLVER AL JUEGO", SettingsMenu::Action::RESUME},
        {"SALIR AL LOBBY", SettingsMenu::Action::LEAVE_GAME},
}};
}  // namespace

SettingsMenu::SettingsMenu(SDL2pp::Renderer& renderer, AudioPlayer& audio):
        renderer(renderer),
        audio(audio),
        title_font(FONT_PATH, TITLE_FONT_SIZE),
        font(FONT_PATH, FONT_SIZE),
        button_font(FONT_PATH, BUTTON_FONT_SIZE),
        panel(renderer, PANEL_PATH),
        button_image(renderer, BUTTON_PATH),
        title_frame(renderer, TITLE_FRAME_PATH),
        title(make_text(title_font, "CONFIGURACIÓN", DARK_BROWN)),
        music{SDL2pp::Rect(CONTENT_X, MUSIC_SLIDER_Y, CONTENT_W, SLIDER_H),
              make_text(font, "Música", TEXT_COLOR)},
        effects{SDL2pp::Rect(CONTENT_X, EFFECTS_SLIDER_Y, CONTENT_W, SLIDER_H),
                make_text(font, "Efectos", TEXT_COLOR)},
        buttons(),
        dragged(Dragged::NONE),
        opened(false),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor) {
    int y = BUTTONS_Y;
    for (const ButtonSpec& spec: BUTTON_SPECS) {
        buttons.push_back(Button{SDL2pp::Rect(BUTTON_X, y, BUTTON_W, BUTTON_H),
                                 make_text(button_font, spec.text, DARK_BROWN), spec.action});
        y += BUTTON_H + BUTTON_SPACING;
    }
}

SDL2pp::Texture SettingsMenu::make_text(SDL2pp::Font& source_font, const std::string& text,
                                        SDL_Color color) {
    SDL2pp::Surface surface = source_font.RenderUTF8_Blended(text, color);
    return SDL2pp::Texture(renderer, surface);
}

bool SettingsMenu::inside(const SDL2pp::Rect& area, int x, int y) {
    return x >= area.x && x < area.x + area.w && y >= area.y && y < area.y + area.h;
}

int SettingsMenu::percent_at(const SDL2pp::Rect& track, int x) {
    const int offset = std::clamp(x - track.x, 0, track.w);
    return offset * MAX_PERCENT / track.w;
}

void SettingsMenu::open() {
    opened = true;
    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    update_hover(x, y);
}

void SettingsMenu::close() {
    opened = false;
    dragged = Dragged::NONE;
    for (Button& button: buttons) {
        button.hovered = false;
    }
    SDL_SetCursor(SDL_GetDefaultCursor());
}

bool SettingsMenu::is_open() const { return opened; }

SettingsMenu::Action SettingsMenu::handle_event(const SDL_Event& event) {
    switch (event.type) {
        case SDL_KEYDOWN:
            if (event.key.keysym.sym == SDLK_ESCAPE && event.key.repeat == 0) {
                return Action::RESUME;
            }
            break;
        case SDL_MOUSEMOTION:
            update_hover(event.motion.x, event.motion.y);
            drag_to(event.motion.x);
            break;
        case SDL_MOUSEBUTTONDOWN:
            if (event.button.button == SDL_BUTTON_LEFT) {
                return press(event.button.x, event.button.y);
            }
            break;
        case SDL_MOUSEBUTTONUP:
            if (event.button.button == SDL_BUTTON_LEFT) {
                release();
            }
            break;
        default:
            break;
    }
    return Action::NONE;
}

SettingsMenu::Action SettingsMenu::press(int x, int y) {
    if (inside(music.bounds, x, y)) {
        dragged = Dragged::MUSIC;
        drag_to(x);
        return Action::NONE;
    }
    if (inside(effects.bounds, x, y)) {
        dragged = Dragged::EFFECTS;
        drag_to(x);
        return Action::NONE;
    }
    for (const Button& button: buttons) {
        if (inside(button.bounds, x, y)) {
            audio.play_click();
            return button.action;
        }
    }
    return Action::NONE;
}

void SettingsMenu::release() {
    if (dragged == Dragged::EFFECTS) {
        audio.play_click();
    }
    dragged = Dragged::NONE;
}

void SettingsMenu::drag_to(int x) {
    switch (dragged) {
        case Dragged::MUSIC:
            audio.set_music_volume(percent_at(music.bounds, x));
            break;
        case Dragged::EFFECTS:
            audio.set_effects_volume(percent_at(effects.bounds, x));
            break;
        case Dragged::NONE:
            break;
    }
}

void SettingsMenu::draw_panel(SDL2pp::Texture& image, int slice, int border,
                              const SDL2pp::Rect& dst) {
    const int src_w = image.GetWidth();
    const int src_h = image.GetHeight();

    const std::array<int, 3> src_x = {0, slice, src_w - slice};
    const std::array<int, 3> src_widths = {slice, src_w - 2 * slice, slice};
    const std::array<int, 3> src_y = {0, slice, src_h - slice};
    const std::array<int, 3> src_heights = {slice, src_h - 2 * slice, slice};

    const std::array<int, 3> dst_x = {dst.x, dst.x + border, dst.x + dst.w - border};
    const std::array<int, 3> dst_widths = {border, dst.w - 2 * border, border};
    const std::array<int, 3> dst_y = {dst.y, dst.y + border, dst.y + dst.h - border};
    const std::array<int, 3> dst_heights = {border, dst.h - 2 * border, border};

    for (size_t row = 0; row < 3; ++row) {
        for (size_t col = 0; col < 3; ++col) {
            renderer.Copy(image,
                          SDL2pp::Rect(src_x[col], src_y[row], src_widths[col], src_heights[row]),
                          SDL2pp::Rect(dst_x[col], dst_y[row], dst_widths[col], dst_heights[row]));
        }
    }
}

void SettingsMenu::draw_slider(Slider& slider, int percent) {
    const SDL2pp::Rect& area = slider.bounds;
    const int track_y = area.y + (area.h - TRACK_H) / 2;

    renderer.SetDrawColor(139, 69, 19, 255);
    renderer.FillRect(SDL2pp::Rect(area.x - TRACK_BORDER, track_y - TRACK_BORDER,
                                   area.w + 2 * TRACK_BORDER, TRACK_H + 2 * TRACK_BORDER));
    renderer.SetDrawColor(86, 22, 12, 255);
    renderer.FillRect(SDL2pp::Rect(area.x, track_y, area.w, TRACK_H));
    renderer.SetDrawColor(179, 85, 0, 255);
    renderer.FillRect(SDL2pp::Rect(area.x, track_y, area.w * percent / MAX_PERCENT, TRACK_H));

    const int handle_x = area.x + area.w * percent / MAX_PERCENT - HANDLE_W / 2;
    const int handle_y = area.y + (area.h - HANDLE_H) / 2;
    renderer.SetDrawColor(86, 22, 12, 255);
    renderer.FillRect(SDL2pp::Rect(handle_x - HANDLE_BORDER, handle_y - HANDLE_BORDER,
                                   HANDLE_W + 2 * HANDLE_BORDER, HANDLE_H + 2 * HANDLE_BORDER));
    renderer.SetDrawColor(233, 170, 68, 255);
    renderer.FillRect(SDL2pp::Rect(handle_x, handle_y, HANDLE_W, HANDLE_H));

    const int label_y = area.y - slider.label.GetHeight() - 6;
    renderer.Copy(slider.label, SDL2pp::NullOpt,
                  SDL2pp::Rect(area.x, label_y, slider.label.GetWidth(), slider.label.GetHeight()));

    SDL2pp::Texture value = make_text(font, std::to_string(percent) + "%", TEXT_COLOR);
    renderer.Copy(value, SDL2pp::NullOpt,
                  SDL2pp::Rect(area.x + area.w - value.GetWidth(), label_y, value.GetWidth(),
                               value.GetHeight()));
}

void SettingsMenu::draw_button(Button& button) {
    renderer.Copy(button_image, SDL2pp::NullOpt, button.bounds);

    if (button.hovered) {
        button_image.SetBlendMode(SDL_BLENDMODE_ADD);
        button_image.SetAlphaMod(HOVER_GLOW);
        renderer.Copy(button_image, SDL2pp::NullOpt, button.bounds);
        button_image.SetBlendMode(SDL_BLENDMODE_BLEND);
        button_image.SetAlphaMod(255);
    }

    renderer.Copy(button.label, SDL2pp::NullOpt,
                  SDL2pp::Rect(button.bounds.x + (button.bounds.w - button.label.GetWidth()) / 2,
                               button.bounds.y + (button.bounds.h - button.label.GetHeight()) / 2,
                               button.label.GetWidth(), button.label.GetHeight()));
}

void SettingsMenu::draw() {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    draw_panel(panel, PANEL_SLICE, PANEL_BORDER, SDL2pp::Rect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H));

    const int frame_w = title.GetWidth() + 2 * TITLE_PADDING_X;
    const int frame_h = title.GetHeight() + 2 * TITLE_PADDING_Y;
    const int frame_x = (WINDOW_SIZE - frame_w) / 2;
    draw_panel(title_frame, TITLE_FRAME_SLICE, TITLE_FRAME_BORDER,
               SDL2pp::Rect(frame_x, TITLE_Y, frame_w, frame_h));
    renderer.Copy(title, SDL2pp::NullOpt,
                  SDL2pp::Rect(frame_x + TITLE_PADDING_X, TITLE_Y + TITLE_PADDING_Y,
                               title.GetWidth(), title.GetHeight()));

    draw_slider(music, audio.music_volume());
    draw_slider(effects, audio.effects_volume());

    for (Button& button: buttons) {
        draw_button(button);
    }
}

void SettingsMenu::update_hover(int x, int y) {
    bool over_usable = inside(music.bounds, x, y) || inside(effects.bounds, x, y);
    for (Button& button: buttons) {
        button.hovered = inside(button.bounds, x, y);
        over_usable = over_usable || button.hovered;
    }
    SDL_SetCursor(over_usable ? hand_cursor.get() : SDL_GetDefaultCursor());
}
