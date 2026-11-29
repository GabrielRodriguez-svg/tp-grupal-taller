#ifndef CLIENT_GAME_GAME_COMPLETED_SCREEN_H_
#define CLIENT_GAME_GAME_COMPLETED_SCREEN_H_

#include <chrono>
#include <memory>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "game/ui/border_image.h"
#include "game/ui/menu_button.h"
#include "game/ui/text_renderer.h"

/*
    Pantalla de felicitaciones que aparece al completar el centro comunitario, es decir, al
    terminar el juego.
*/
class GameCompletedScreen {
private:
    using Clock = std::chrono::steady_clock;
    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    SDL2pp::Renderer& renderer;
    AudioPlayer& audio;
    TextRenderer title_text;
    TextRenderer body_text;
    TextRenderer button_text;
    BorderImage panel;
    BorderImage title_frame;
    SDL2pp::Texture button_image;
    SDL2pp::Texture button_hover_image;
    SDL2pp::Texture title;
    SDL2pp::Texture first_line;
    SDL2pp::Texture second_line;
    std::vector<SDL2pp::Texture> flowers;
    MenuButton continue_button;
    Clock::time_point opened_at;
    bool opened;
    CursorPtr hand_cursor;

    int flower_frame(int flower_index) const;
    void update_hover(int x, int y);
    void draw_centered(SDL2pp::Texture& texture, int y);
    void draw_title();
    void draw_flowers();

public:
    GameCompletedScreen(SDL2pp::Renderer& renderer, AudioPlayer& audio);

    void open();
    void close();
    bool is_open() const;

    bool handle_event(const SDL_Event& event);
    void draw();

    GameCompletedScreen(const GameCompletedScreen&) = delete;
    GameCompletedScreen& operator=(const GameCompletedScreen&) = delete;
};

#endif  // CLIENT_GAME_GAME_COMPLETED_SCREEN_H_
