#ifndef CLIENT_GAME_SETTINGS_MENU_H_
#define CLIENT_GAME_SETTINGS_MENU_H_

#include <memory>
#include <string>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"

class SettingsMenu {
public:
    enum class Action { NONE, RESUME, REQUEST_MULTIPLAYER_CODE, LEAVE_GAME };

private:
    enum class Dragged { NONE, MUSIC, EFFECTS };

    struct Slider {
        SDL2pp::Rect bounds;
        SDL2pp::Texture label;
    };

    struct Button {
        SDL2pp::Rect bounds;
        SDL2pp::Texture label;
        Action action;
        bool hovered = false;
    };

    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    SDL2pp::Renderer& renderer;
    AudioPlayer& audio;
    SDL2pp::Font title_font;
    SDL2pp::Font font;
    SDL2pp::Font button_font;
    SDL2pp::Texture panel;
    SDL2pp::Texture button_image;
    SDL2pp::Texture title_frame;
    SDL2pp::Texture title;
    Slider music;
    Slider effects;
    std::vector<Button> buttons;
    Dragged dragged;
    bool opened;
    CursorPtr hand_cursor;

    SDL2pp::Texture make_text(SDL2pp::Font& source_font, const std::string& text, SDL_Color color);

    static bool inside(const SDL2pp::Rect& area, int x, int y);

    static int percent_at(const SDL2pp::Rect& track, int x);

    Action press(int x, int y);
    void release();
    void drag_to(int x);

    void draw_panel(SDL2pp::Texture& image, int slice, int border, const SDL2pp::Rect& dst);
    void draw_slider(Slider& slider, int percent);
    void draw_button(Button& button);

    void update_hover(int x, int y);

public:
    SettingsMenu(SDL2pp::Renderer& renderer, AudioPlayer& audio);

    void open();
    void close();
    bool is_open() const;

    Action handle_event(const SDL_Event& event);

    void draw();

    SettingsMenu(const SettingsMenu&) = delete;
    SettingsMenu& operator=(const SettingsMenu&) = delete;
};

#endif  // CLIENT_GAME_SETTINGS_MENU_H_
