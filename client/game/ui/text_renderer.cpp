#include "text_renderer.h"

TextRenderer::TextRenderer(SDL2pp::Renderer& renderer, const std::string& font_path, int size):
        renderer(renderer), font(font_path, size) {}

SDL2pp::Texture TextRenderer::render(const std::string& text, SDL_Color color) {
    SDL2pp::Surface surface = font.RenderUTF8_Blended(text, color);
    return SDL2pp::Texture(renderer, surface);
}

int TextRenderer::width_of(const std::string& text) const { return font.GetSizeUTF8(text).x; }
