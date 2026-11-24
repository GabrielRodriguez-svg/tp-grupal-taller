#include "menu_button.h"

#include <utility>

namespace {
constexpr int LABEL_MAX_WIDTH_PERCENT = 80;
}  // namespace

MenuButton::MenuButton(SDL2pp::Renderer& renderer, SDL2pp::Texture& image,
                       SDL2pp::Texture& hover_image, SDL2pp::Texture&& label,
                       const SDL2pp::Rect& bounds):
        renderer(renderer),
        image(image),
        hover_image(hover_image),
        label(std::move(label)),
        bounds(bounds),
        hovered(false) {}

bool MenuButton::contains(int x, int y) const {
    return x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h;
}

void MenuButton::set_hovered(bool is_hovered) { hovered = is_hovered; }

void MenuButton::draw() {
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
}
