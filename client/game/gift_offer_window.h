#ifndef CLIENT_GAME_GIFT_OFFER_WINDOW_H_
#define CLIENT_GAME_GIFT_OFFER_WINDOW_H_

#include <cstdint>
#include <memory>
#include <optional>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "common/protocol/game/client_to_server/answer_gift.h"
#include "common/protocol/game/server_to_client/gift_offer.h"
#include "common/protocol/inventory/item_info.h"
#include "game/item_catalog.h"
#include "game/ui/border_image.h"
#include "game/ui/menu_button.h"
#include "game/ui/text_renderer.h"

/*
    Cartel que aparece cuando otro jugador te ofrece un regalo: muestra quién lo manda y qué
    ítem es, y ofrece los botones para aceptarlo o rechazarlo.
*/
class GiftOfferWindow {
private:
    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    SDL2pp::Renderer& renderer;
    AudioPlayer& audio;
    ItemCatalog catalog;
    TextRenderer title_text;
    TextRenderer body_text;
    TextRenderer button_text;
    BorderImage panel;
    BorderImage title_frame;
    SDL2pp::Texture button_image;
    SDL2pp::Texture button_hover_image;
    SDL2pp::Texture title;
    std::optional<SDL2pp::Texture> sender_line;
    std::optional<SDL2pp::Texture> amount_line;
    MenuButton accept_button;
    MenuButton refuse_button;
    ItemInfo item;
    uint16_t current_gift;
    bool opened;
    CursorPtr hand_cursor;

    void update_hover(int x, int y);
    void draw_centered(SDL2pp::Texture& texture, int y);
    void draw_title();
    void draw_item();

public:
    GiftOfferWindow(SDL2pp::Renderer& renderer, AudioPlayer& audio);

    void open(const GiftOfferDTO& offer);
    void close();
    bool is_open() const;
    uint16_t gift_id() const;

    std::optional<AnswerGiftDTO> handle_event(const SDL_Event& event);
    void draw();

    GiftOfferWindow(const GiftOfferWindow&) = delete;
    GiftOfferWindow& operator=(const GiftOfferWindow&) = delete;
};

#endif  // CLIENT_GAME_GIFT_OFFER_WINDOW_H_
