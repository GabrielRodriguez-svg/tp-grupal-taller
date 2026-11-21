#ifndef CLIENT_GAME_UI_SLIDER_H_
#define CLIENT_GAME_UI_SLIDER_H_

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "text_renderer.h"

/*
    Barra deslizante horizontal de los menúes del juego, con su etiqueta y su valor en porcentaje.
*/
class Slider {
private:
    SDL2pp::Renderer& renderer;
    TextRenderer& text_renderer;
    SDL2pp::Texture label;
    SDL2pp::Texture value_text;
    SDL2pp::Rect bounds;
    int current_percent;
    bool dragging;

    int percent_at(int x) const;
    void fill(const SDL_Color& color, const SDL2pp::Rect& area);

public:
    Slider(SDL2pp::Renderer& renderer, TextRenderer& text_renderer, const std::string& label_text,
           const SDL2pp::Rect& bounds);

    bool contains(int x, int y) const;
    int percent() const;
    void set_percent(int percent);
    bool press(int x, int y);
    bool drag_to(int x);
    bool release();
    void draw();
};

#endif  // CLIENT_GAME_UI_SLIDER_H_
