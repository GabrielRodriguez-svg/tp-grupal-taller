#ifndef CLIENT_GAME_UI_TOGGLE_H_
#define CLIENT_GAME_UI_TOGGLE_H_

#include <SDL2pp/SDL2pp.hh>

/*
    Interruptor con etiqueta para los menús: dibuja un sprite de activado/desactivado y, pegado a
    su derecha, el texto.
*/
class Toggle {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Texture& on_image;
    SDL2pp::Texture& off_image;
    SDL2pp::Texture label;
    SDL2pp::Rect bounds;
    bool on;

    static int image_width(const SDL2pp::Texture& image, int height);
    static int group_width(const SDL2pp::Texture& image, const SDL2pp::Texture& label, int height);

public:
    Toggle(SDL2pp::Renderer& renderer, SDL2pp::Texture& on_image, SDL2pp::Texture& off_image,
           SDL2pp::Texture&& label, int center_x, int y, int height);

    bool contains(int x, int y) const;
    void flip();
    bool is_on() const;
    void draw();
};

#endif  // CLIENT_GAME_UI_TOGGLE_H_
