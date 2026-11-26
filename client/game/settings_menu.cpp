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
constexpr const char* TOGGLE_ON_PATH = ASSETS_DIR "/ui/enabled_button.png";
constexpr const char* TOGGLE_OFF_PATH = ASSETS_DIR "/ui/disabled_button.png";

// colors
constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};
constexpr SDL_Color WHITE = {255, 255, 255, 255};

// sizes and titles
constexpr int FONT_SIZE = 24;
constexpr int PANEL_SLICE = 70;
constexpr int PANEL_BORDER = 40;
constexpr int PANEL_W = 460;
constexpr int PANEL_H = 665;
constexpr int PANEL_X = (WINDOW_SIZE - PANEL_W) / 2;
constexpr int PANEL_Y = (WINDOW_SIZE - PANEL_H) / 2;
constexpr int TITLE_FONT_SIZE = 36;
constexpr int TITLE_FRAME_SLICE = 48;
constexpr int TITLE_FRAME_BORDER = 12;
constexpr int TITLE_Y = PANEL_Y + 45;
constexpr int TITLE_PADDING_X = 40;
constexpr int TITLE_PADDING_Y = 14;
constexpr int CONTENT_W = 300;
constexpr int CONTENT_X = PANEL_X + (PANEL_W - CONTENT_W) / 2;

// sliders
constexpr int MUSIC_SLIDER_Y = PANEL_Y + 165;
constexpr int EFFECTS_SLIDER_Y = PANEL_Y + 240;
constexpr int SLIDER_H = 28;
constexpr uint8_t OVERLAY_ALPHA = 150;

// buttons
constexpr int BUTTON_FONT_SIZE = 24;
constexpr int BUTTON_IMAGE_W = 544;
constexpr int BUTTON_IMAGE_H = 200;
constexpr int BUTTONS_Y = PANEL_Y + 460;
constexpr int BUTTON_W = CONTENT_W;
constexpr int BUTTON_H = 80;
constexpr int BUTTON_X = PANEL_X + (PANEL_W - BUTTON_W) / 2;
constexpr int BUTTON_SPACING = 0;
constexpr int HOVER_WHITE = 50;

// multijugador
constexpr int MULTIPLAYER_ROW_Y = PANEL_Y + 285;
constexpr int MULTIPLAYER_ROW_H = 40;
constexpr int CODE_CAPTION_Y = PANEL_Y + 340;
constexpr int CODE_FRAME_Y = PANEL_Y + 375;


struct ButtonSpec {
    const char* text;
    SettingsMenu::Action action;
};

constexpr std::array<ButtonSpec, 2> BUTTON_SPECS = {{
        {"VOLVER AL JUEGO", SettingsMenu::Action::RESUME},
        {"SALIR", SettingsMenu::Action::LEAVE_GAME},
}};
}  // namespace

SettingsMenu::SettingsMenu(SDL2pp::Renderer& renderer, AudioPlayer& audio):
        renderer(renderer),
        audio(audio),
        title_text(renderer, FONT_PATH, TITLE_FONT_SIZE),
        body_text(renderer, FONT_PATH, FONT_SIZE),
        button_text(renderer, FONT_PATH, BUTTON_FONT_SIZE),
        panel(renderer, PANEL_PATH, PANEL_SLICE, PANEL_BORDER),
        button_image(renderer, BUTTON_PATH),
        button_hover_image(make_hover_image(renderer, BUTTON_PATH)),
        title_frame(renderer, TITLE_FRAME_PATH, TITLE_FRAME_SLICE, TITLE_FRAME_BORDER),
        title(title_text.render("CONFIGURACIÓN", DARK_BROWN)),
        music(renderer, body_text, "Música",
              SDL2pp::Rect(CONTENT_X, MUSIC_SLIDER_Y, CONTENT_W, SLIDER_H)),
        effects(renderer, body_text, "Efectos",
                SDL2pp::Rect(CONTENT_X, EFFECTS_SLIDER_Y, CONTENT_W, SLIDER_H)),
        toggle_on_image(renderer, TOGGLE_ON_PATH),
        toggle_off_image(renderer, TOGGLE_OFF_PATH),
        multiplayer(renderer, toggle_on_image, toggle_off_image,
                    body_text.render("Multijugador", WHITE), WINDOW_SIZE / 2, MULTIPLAYER_ROW_Y,
                    MULTIPLAYER_ROW_H),
        code_caption(body_text.render("Código", WHITE)),
        code_value(),
        shown_code(),
        options(),
        opened(false),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor) {
    int y = BUTTONS_Y;
    for (const ButtonSpec& spec: BUTTON_SPECS) {
        options.push_back(Option{MenuButton(renderer, button_image, button_hover_image,
                                            button_text.render(spec.text, DARK_BROWN),
                                            SDL2pp::Rect(BUTTON_X, y, BUTTON_W, BUTTON_H)),
                                 spec.action});
        y += BUTTON_H + BUTTON_SPACING;
    }
}

void SettingsMenu::open() {
    opened = true;
    music.set_percent(audio.music_volume());
    effects.set_percent(audio.effects_volume());
    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    update_hover(x, y);
}

void SettingsMenu::close() {
    opened = false;
    music.release();
    effects.release();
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

void SettingsMenu::draw() {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    panel.draw(SDL2pp::Rect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H));
    draw_framed(title, TITLE_Y);

    music.draw();
    effects.draw();
    multiplayer.draw();

    if (code_value && multiplayer.is_on()) {
        renderer.Copy(code_caption, SDL2pp::NullOpt,
                      SDL2pp::Rect((WINDOW_SIZE - code_caption.GetWidth()) / 2, CODE_CAPTION_Y,
                                   code_caption.GetWidth(), code_caption.GetHeight()));
        draw_framed(*code_value, CODE_FRAME_Y);
    }

    for (Option& option: options) {
        option.button.draw();
    }
}

void SettingsMenu::set_code(const std::string& new_code) {
    if (new_code == shown_code) {
        return;
    }
    shown_code = new_code;
    code_value = title_text.render(new_code, DARK_BROWN);
}

// private methods

void SettingsMenu::update_hover(int x, int y) {
    bool over_usable = music.contains(x, y) || effects.contains(x, y) || multiplayer.contains(x, y);
    for (Option& option: options) {
        const bool over = option.button.contains(x, y);
        option.button.set_hovered(over);
        over_usable = over_usable || over;
    }
    SDL_SetCursor(over_usable ? hand_cursor.get() : SDL_GetDefaultCursor());
}

SettingsMenu::Action SettingsMenu::press(int x, int y) {
    if (music.press(x, y)) {
        audio.set_music_volume(music.percent());
        return Action::NONE;
    }
    if (effects.press(x, y)) {
        audio.set_effects_volume(effects.percent());
        return Action::NONE;
    }
    if (multiplayer.contains(x, y)) {
        audio.play_click();
        multiplayer.flip();
        return multiplayer.is_on() ? Action::REQUEST_MULTIPLAYER_CODE : Action::NONE;
    }
    for (const Option& option: options) {
        if (option.button.contains(x, y)) {
            audio.play_click();
            return option.action;
        }
    }
    return Action::NONE;
}

void SettingsMenu::release() {
    music.release();
    if (effects.release()) {
        audio.play_click();
    }
}

void SettingsMenu::drag_to(int x) {
    if (music.drag_to(x)) {
        audio.set_music_volume(music.percent());
    }
    if (effects.drag_to(x)) {
        audio.set_effects_volume(effects.percent());
    }
}

SDL2pp::Texture SettingsMenu::make_hover_image(SDL2pp::Renderer& renderer,
                                               const std::string& path) {
    SDL2pp::Surface loaded(path);
    SDL2pp::Surface surface(SDL_ConvertSurfaceFormat(loaded.Get(), SDL_PIXELFORMAT_RGBA32, 0));

    uint8_t* pixels = static_cast<uint8_t*>(surface.Get()->pixels);
    const int pitch = surface.Get()->pitch;
    for (int y = 0; y < surface.Get()->h; ++y) {
        for (int x = 0; x < surface.Get()->w; ++x) {
            uint8_t* pixel = pixels + y * pitch + x * 4;
            if (pixel[3] == 0) {
                continue;
            }
            for (int channel = 0; channel < 3; ++channel) {
                pixel[channel] = (pixel[channel] * (255 - HOVER_WHITE) + 255 * HOVER_WHITE) / 255;
            }
        }
    }

    return SDL2pp::Texture(renderer, surface);
}

void SettingsMenu::draw_framed(SDL2pp::Texture& text, int y) {
    const int frame_w = text.GetWidth() + 2 * TITLE_PADDING_X;
    const int frame_h = text.GetHeight() + 2 * TITLE_PADDING_Y;
    const int frame_x = (WINDOW_SIZE - frame_w) / 2;
    title_frame.draw(SDL2pp::Rect(frame_x, y, frame_w, frame_h));
    renderer.Copy(text, SDL2pp::NullOpt,
                  SDL2pp::Rect(frame_x + TITLE_PADDING_X, y + TITLE_PADDING_Y, text.GetWidth(),
                               text.GetHeight()));
}
