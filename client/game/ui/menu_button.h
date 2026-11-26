#ifndef CLIENT_GAME_UI_MENU_BUTTON_H_
#define CLIENT_GAME_UI_MENU_BUTTON_H_

#include <string>

#include <SDL2pp/SDL2pp.hh>

/*
    Botón de los menúes del juego: dibuja su imagen y su etiqueta. No sabe qué acción dispara, eso
   lo decide quien lo usa.
*/
class MenuButton {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Texture& image;
    SDL2pp::Texture& hover_image;
    SDL2pp::Texture label;
    SDL2pp::Rect bounds;
    bool hovered;
    bool enabled;

public:
    MenuButton(SDL2pp::Renderer& renderer, SDL2pp::Texture& image, SDL2pp::Texture& hover_image,
               SDL2pp::Texture&& label, const SDL2pp::Rect& bounds);

    bool contains(int x, int y) const;
    void set_hovered(bool is_hovered);
    void draw();
    static SDL2pp::Texture make_hover_image(SDL2pp::Renderer& renderer, const std::string& path);
    void set_enabled(bool is_enabled);
};

#endif  // CLIENT_GAME_UI_MENU_BUTTON_H_
