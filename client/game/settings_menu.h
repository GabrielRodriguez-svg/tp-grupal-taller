#ifndef CLIENT_GAME_SETTINGS_MENU_H_
#define CLIENT_GAME_SETTINGS_MENU_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "game/ui/border_image.h"
#include "game/ui/menu_button.h"
#include "game/ui/slider.h"
#include "game/ui/text_renderer.h"
#include "game/ui/toggle.h"

/*
    Menú de configuración que se abre sobre la partida: contiene los componentes requeridos por el
   enunciado.
*/
class SettingsMenu {
public:
    enum class Action { NONE, RESUME, REQUEST_MULTIPLAYER_CODE, LEAVE_GAME };

private:
    struct Option {
        MenuButton button;
        Action action;
    };

    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    SDL2pp::Renderer& renderer;
    AudioPlayer& audio;
    TextRenderer title_text;
    TextRenderer body_text;
    TextRenderer button_text;
    BorderImage panel;
    SDL2pp::Texture button_image;
    SDL2pp::Texture button_hover_image;
    BorderImage title_frame;
    SDL2pp::Texture title;
    Slider music;
    Slider effects;
    SDL2pp::Texture toggle_on_image;
    SDL2pp::Texture toggle_off_image;
    Toggle multiplayer;
    SDL2pp::Texture code_caption;
    std::optional<SDL2pp::Texture> code_value;
    std::string shown_code;
    std::vector<Option> options;
    bool opened;
    CursorPtr hand_cursor;

    void update_hover(int x, int y);
    Action press(int x, int y);
    void release();
    void drag_to(int x);
    static SDL2pp::Texture make_hover_image(SDL2pp::Renderer& renderer, const std::string& path);
    void draw_framed(SDL2pp::Texture& text, int y);

public:
    SettingsMenu(SDL2pp::Renderer& renderer, AudioPlayer& audio);

    void open();
    void close();
    bool is_open() const;
    Action handle_event(const SDL_Event& event);
    void draw();
    void set_code(const std::string& new_code);

    SettingsMenu(const SettingsMenu&) = delete;
    SettingsMenu& operator=(const SettingsMenu&) = delete;
};

#endif  // CLIENT_GAME_SETTINGS_MENU_H_
