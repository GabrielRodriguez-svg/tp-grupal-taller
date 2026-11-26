#ifndef CLIENT_GAME_UI_TOGGLE_H_
#define CLIENT_GAME_UI_TOGGLE_H_

#include <SDL2pp/SDL2pp.hh>

/*
    Interruptor con etiqueta para los menús: dibuja el texto a la izquierda y un sprite de
    activado/desactivado a la derecha. Solo guarda su estado, quien lo usa decide qué provoca.
*/
class Toggle {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Texture& on_image;
    SDL2pp::Texture& off_image;
    SDL2pp::Texture label;
    SDL2pp::Rect bounds;
    bool on;

public:
    Toggle(SDL2pp::Renderer& renderer, SDL2pp::Texture& on_image, SDL2pp::Texture& off_image,
           SDL2pp::Texture&& label, const SDL2pp::Rect& bounds);

    bool contains(int x, int y) const;
    void flip();
    bool is_on() const;
    void draw();
};

#endif  // CLIENT_GAME_UI_TOGGLE_H_
