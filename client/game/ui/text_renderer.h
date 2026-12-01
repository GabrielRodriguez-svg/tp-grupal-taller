#ifndef CLIENT_GAME_UI_TEXT_RENDERER_H_
#define CLIENT_GAME_UI_TEXT_RENDERER_H_

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

/*
    Fuente con un tamaño determinado que convierte texto en texturas listas para dibujar.
*/
class TextRenderer {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Font font;


public:
    TextRenderer(SDL2pp::Renderer& renderer, const std::string& font_path, int size);

    SDL2pp::Texture render(const std::string& text, SDL_Color color);
    int width_of(const std::string& text) const;
};

#endif  // CLIENT_GAME_UI_TEXT_RENDERER_H_
