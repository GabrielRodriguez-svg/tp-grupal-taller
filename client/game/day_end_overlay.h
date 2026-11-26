#ifndef CLIENT_GAME_DAY_END_OVERLAY_H_
#define CLIENT_GAME_DAY_END_OVERLAY_H_

#include <cstdint>
#include <memory>
#include <optional>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "common/protocol/game/server_to_client/day_ended.h"
#include "game/ui/border_image.h"
#include "game/ui/menu_button.h"
#include "game/ui/text_renderer.h"

using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

/*
    Pantalla de fin de día: oscurece la partida, dice el motivo, muestra cuántos jugadores
    confirmaron y ofrece el botón para confirmar.
*/
class DayEndOverlay {
private:
    SDL2pp::Renderer& renderer;
    AudioPlayer& audio;
    TextRenderer title_text;
    TextRenderer body_text;
    TextRenderer button_text;
    BorderImage panel;
    BorderImage title_frame;
    SDL2pp::Texture button_image;
    SDL2pp::Texture button_hover_image;
    SDL2pp::Texture clock_ended_title;
    SDL2pp::Texture unconscious_title;
    std::optional<SDL2pp::Texture> progress;
    MenuButton confirm_button;
    DayEndedReason reason;
    uint8_t shown_confirmed;
    uint8_t shown_total;
    bool opened;
    bool confirmed;
    CursorPtr hand_cursor;

    void update_hover(int x, int y);
    void draw_centered(SDL2pp::Texture& texture, int y);
    void draw_framed(SDL2pp::Texture& text, int y);

public:
    DayEndOverlay(SDL2pp::Renderer& renderer, AudioPlayer& audio);

    void open(DayEndedReason ended_reason);
    void close();
    bool is_open() const;
    bool handle_event(const SDL_Event& event);
    void set_progress(uint8_t confirmed_players, uint8_t total_players);
    void draw();

    DayEndOverlay(const DayEndOverlay&) = delete;
    DayEndOverlay& operator=(const DayEndOverlay&) = delete;
};

#endif  // CLIENT_GAME_DAY_END_OVERLAY_H_
