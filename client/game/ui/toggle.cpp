#include "game/ui/toggle.h"

#include <utility>

Toggle::Toggle(SDL2pp::Renderer& renderer, SDL2pp::Texture& on_image, SDL2pp::Texture& off_image,
               SDL2pp::Texture&& label, const SDL2pp::Rect& bounds):
        renderer(renderer),
        on_image(on_image),
        off_image(off_image),
        label(std::move(label)),
        bounds(bounds),
        on(false) {}

bool Toggle::contains(int x, int y) const {
    return x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h;
}

void Toggle::flip() { on = !on; }

bool Toggle::is_on() const { return on; }

void Toggle::draw() {
    renderer.Copy(label, SDL2pp::NullOpt,
                  SDL2pp::Rect(bounds.x, bounds.y + (bounds.h - label.GetHeight()) / 2,
                               label.GetWidth(), label.GetHeight()));

    SDL2pp::Texture& image = on ? on_image : off_image;
    const int image_w = image.GetWidth() * bounds.h / image.GetHeight();
    renderer.Copy(image, SDL2pp::NullOpt,
                  SDL2pp::Rect(bounds.x + bounds.w - image_w, bounds.y, image_w, bounds.h));
}
