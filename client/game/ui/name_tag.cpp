#include "game/ui/name_tag.h"

namespace {
constexpr SDL_Color WHITE = {255, 255, 255, 255};
constexpr SDL_Color BLACK = {0, 0, 0, 255};
constexpr int SHADOW_OFFSET = 2;
constexpr int NAME_GAP = -4;
}  // namespace

NameTag::NameTag(SDL2pp::Renderer& renderer, TextRenderer& font, const std::string& name):
        renderer(renderer), text(font.render(name, WHITE)), shadow(font.render(name, BLACK)) {}

void NameTag::draw(int center_x, int sprite_top) {
    const int width = text.GetWidth();
    const int height = text.GetHeight();
    const int x = center_x - width / 2;
    const int y = sprite_top - NAME_GAP - height;

    renderer.Copy(shadow, SDL2pp::NullOpt,
                  SDL2pp::Rect(x + SHADOW_OFFSET, y + SHADOW_OFFSET, width, height));
    renderer.Copy(text, SDL2pp::NullOpt, SDL2pp::Rect(x, y, width, height));
}
