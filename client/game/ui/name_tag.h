#ifndef CLIENT_GAME_UI_NAME_TAG_H_
#define CLIENT_GAME_UI_NAME_TAG_H_

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "game/ui/text_renderer.h"

/*
    Nombre de un jugador dibujado sobre su personaje.
*/
class NameTag {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Texture text;
    SDL2pp::Texture shadow;

public:
    NameTag(SDL2pp::Renderer& renderer, TextRenderer& font, const std::string& name);

    void draw(int center_x, int sprite_top);
};

#endif  // CLIENT_GAME_UI_NAME_TAG_H_
