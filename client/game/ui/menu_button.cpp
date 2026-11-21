#include "menu_button.h"

#include <utility>

#include <SDL2/SDL.h>

namespace {
constexpr uint8_t HOVER_GLOW = 60;
constexpr uint8_t FULL_OPACITY = 255;
}  // namespace

MenuButton::MenuButton(SDL2pp::Renderer& renderer, SDL2pp::Texture& image, SDL2pp::Texture&& label,
                       const SDL2pp::Rect& bounds):
        renderer(renderer), image(image), label(std::move(label)), bounds(bounds), hovered(false) {}

bool MenuButton::contains(int x, int y) const {
    return x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h;
}

void MenuButton::set_hovered(bool is_hovered) { hovered = is_hovered; }

void MenuButton::draw() {
    renderer.Copy(image, SDL2pp::NullOpt, bounds);

    if (hovered) {
        image.SetBlendMode(SDL_BLENDMODE_ADD);
        image.SetAlphaMod(HOVER_GLOW);
        renderer.Copy(image, SDL2pp::NullOpt, bounds);
        image.SetBlendMode(SDL_BLENDMODE_BLEND);
        image.SetAlphaMod(FULL_OPACITY);
    }

    renderer.Copy(label, SDL2pp::NullOpt,
                  SDL2pp::Rect(bounds.x + (bounds.w - label.GetWidth()) / 2,
                               bounds.y + (bounds.h - label.GetHeight()) / 2, label.GetWidth(),
                               label.GetHeight()));
}
