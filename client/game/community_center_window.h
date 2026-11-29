#ifndef CLIENT_GAME_COMMUNITY_CENTER_WINDOW_H_
#define CLIENT_GAME_COMMUNITY_CENTER_WINDOW_H_

#include <cstdint>
#include <memory>
#include <optional>
#include <variant>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "common/center_state/game_sets.h"
#include "common/protocol/game/client_to_server/donate_coins.h"
#include "common/protocol/game/client_to_server/donate_item.h"
#include "game/game_state.h"
#include "game/item_icon_drawer.h"
#include "game/ui/border_image.h"
#include "game/ui/menu_button.h"
#include "game/ui/text_renderer.h"

/*
    Panel del centro comunitario: lista los cinco sets con sus requisitos y si están completos,
    y permite donar el ítem seleccionado o monedas.
*/
class CommunityCenterWindow {
public:
    using Donation = std::variant<DonateItemDTO, DonateCoinsDTO>;

private:
    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    struct SetRow {
        SetType type;
        SDL2pp::Texture icon;
        SDL2pp::Texture name;
        SDL2pp::Texture requirement;

        SetRow(SetType type, SDL2pp::Texture&& icon, SDL2pp::Texture&& name,
               SDL2pp::Texture&& requirement);
    };

    SDL2pp::Renderer& renderer;
    AudioPlayer& audio;
    ItemIconDrawer icons;
    TextRenderer title_text;
    TextRenderer name_text;
    TextRenderer small_text;
    TextRenderer button_text;
    BorderImage panel;
    BorderImage title_frame;
    SDL2pp::Texture button_image;
    SDL2pp::Texture button_hover_image;
    SDL2pp::Texture title;
    SDL2pp::Texture done_label;
    SDL2pp::Texture pending_label;
    SDL2pp::Texture coins_label;
    std::vector<SetRow> rows;
    std::optional<SDL2pp::Texture> amount_label;
    MenuButton minus_button;
    MenuButton plus_button;
    MenuButton donate_button;
    MenuButton coins_small;
    MenuButton coins_medium;
    MenuButton coins_large;
    int amount;
    int shown_amount;
    bool opened;
    CursorPtr hand_cursor;

    void update_hover(int x, int y);
    std::optional<Donation> click_at(int x, int y, const GameState& state);
    std::optional<uint32_t> coins_at(int x, int y) const;
    void refresh_amount_label();
    void draw_at(SDL2pp::Texture& texture, int x, int y);
    void draw_title();
    void draw_rows(const GameState& state);
    void draw_donation_controls(const GameState& state);

public:
    CommunityCenterWindow(SDL2pp::Renderer& renderer, AudioPlayer& audio);

    void open();
    void close();
    bool is_open() const;
    std::optional<Donation> handle_event(const SDL_Event& event, const GameState& state);
    void draw(const GameState& state);

    CommunityCenterWindow(const CommunityCenterWindow&) = delete;
    CommunityCenterWindow& operator=(const CommunityCenterWindow&) = delete;
};

#endif  // CLIENT_GAME_COMMUNITY_CENTER_WINDOW_H_
