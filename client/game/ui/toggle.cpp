#include "game/ui/toggle.h"

#include <utility>

namespace {
constexpr int LABEL_GAP = 8;
}  // namespace

Toggle::Toggle(SDL2pp::Renderer& renderer, SDL2pp::Texture& on_image, SDL2pp::Texture& off_image,
               SDL2pp::Texture&& label, int center_x, int y, int height):
        renderer(renderer),
        on_image(on_image),
        off_image(off_image),
        label(std::move(label)),
        bounds(center_x - group_width(on_image, this->label, height) / 2, y,
               group_width(on_image, this->label, height), height),
        on(false) {}

bool Toggle::contains(int x, int y) const {
    return x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h;
}

void Toggle::flip() { on = !on; }

bool Toggle::is_on() const { return on; }

void Toggle::draw() {
    SDL2pp::Texture& image = on ? on_image : off_image;
    const int image_w = image_width(image, bounds.h);
    renderer.Copy(image, SDL2pp::NullOpt, SDL2pp::Rect(bounds.x, bounds.y, image_w, bounds.h));

    renderer.Copy(label, SDL2pp::NullOpt,
                  SDL2pp::Rect(bounds.x + image_w + LABEL_GAP,
                               bounds.y + (bounds.h - label.GetHeight()) / 2, label.GetWidth(),
                               label.GetHeight()));
}

// private methods

int Toggle::image_width(const SDL2pp::Texture& image, int height) {
    return image.GetWidth() * height / image.GetHeight();
}

int Toggle::group_width(const SDL2pp::Texture& image, const SDL2pp::Texture& label, int height) {
    return image_width(image, height) + LABEL_GAP + label.GetWidth();
}
