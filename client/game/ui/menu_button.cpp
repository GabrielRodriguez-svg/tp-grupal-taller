#include "menu_button.h"

#include <utility>

namespace {
constexpr int LABEL_MAX_WIDTH_PERCENT = 80;
constexpr uint8_t DISABLED_MOD = 110;
constexpr int HOVER_WHITE = 50;
}  // namespace

MenuButton::MenuButton(SDL2pp::Renderer& renderer, SDL2pp::Texture& image,
                       SDL2pp::Texture& hover_image, SDL2pp::Texture&& label,
                       const SDL2pp::Rect& bounds):
        renderer(renderer),
        image(image),
        hover_image(hover_image),
        label(std::move(label)),
        bounds(bounds),
        hovered(false),
        enabled(true) {}

bool MenuButton::contains(int x, int y) const {
    return x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h;
}

void MenuButton::set_hovered(bool is_hovered) { hovered = is_hovered; }

void MenuButton::draw() {
    if (!enabled) {
        image.SetColorMod(DISABLED_MOD, DISABLED_MOD, DISABLED_MOD);
        label.SetColorMod(DISABLED_MOD, DISABLED_MOD, DISABLED_MOD);
    }

    renderer.Copy(hovered ? hover_image : image, SDL2pp::NullOpt, bounds);

    int label_w = label.GetWidth();
    int label_h = label.GetHeight();
    const int max_w = bounds.w * LABEL_MAX_WIDTH_PERCENT / 100;
    if (label_w > max_w) {
        label_h = label_h * max_w / label_w;
        label_w = max_w;
    }

    renderer.Copy(label, SDL2pp::NullOpt,
                  SDL2pp::Rect(bounds.x + (bounds.w - label_w) / 2,
                               bounds.y + (bounds.h - label_h) / 2, label_w, label_h));

    if (!enabled) {
        image.SetColorMod(255, 255, 255);
        label.SetColorMod(255, 255, 255);
    }
}

SDL2pp::Texture MenuButton::make_hover_image(SDL2pp::Renderer& renderer, const std::string& path) {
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

void MenuButton::set_enabled(bool is_enabled) { enabled = is_enabled; }
