#ifndef CLIENT_GAME_UI_BORDER_IMAGE_H_
#define CLIENT_GAME_UI_BORDER_IMAGE_H_

#include <string>

#include <SDL2pp/SDL2pp.hh>

/*
    Imagen que se puede dibujar en cualquier tamaño sin deformar sus esquinas.
*/
class BorderImage {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Texture image;
    int slice;
    int border;

public:
    BorderImage(SDL2pp::Renderer& renderer, const std::string& path, int slice, int border);

    void draw(const SDL2pp::Rect& dst);
};

#endif  // CLIENT_GAME_UI_BORDER_IMAGE_H_
