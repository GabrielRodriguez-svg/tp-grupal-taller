#include "game/gift_offer_window.h"

#include <algorithm>
#include <string>

#include "window_size.h"

static constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
static constexpr const char* PANEL_PATH = ASSETS_DIR "/ui/panel.png";
static constexpr const char* BUTTON_PATH = ASSETS_DIR "/ui/button.png";
static constexpr const char* TITLE_FRAME_PATH = ASSETS_DIR "/ui/title_frame.png";

static constexpr SDL_Color WHITE = {255, 255, 255, 255};
static constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};

static constexpr uint8_t SHADE_ALPHA = 170;
static constexpr int TITLE_FRAME_SLICE = 48;
static constexpr int TITLE_FRAME_BORDER = 12;
static constexpr int TITLE_PADDING_X = 30;
static constexpr int TITLE_PADDING_Y = 14;
static constexpr int TITLE_FONT_SIZE = 28;
static constexpr int BODY_FONT_SIZE = 24;
static constexpr int BUTTON_FONT_SIZE = 22;
static constexpr int PANEL_SLICE = 70;
static constexpr int PANEL_BORDER = 40;
static constexpr int PANEL_W = 460;
static constexpr int PANEL_H = 340;
static constexpr int PANEL_X = (WINDOW_WIDTH - PANEL_W) / 2;
static constexpr int PANEL_Y = (WINDOW_HEIGHT - PANEL_H) / 2;
static constexpr int TITLE_Y = PANEL_Y + 45;
static constexpr int SENDER_Y = PANEL_Y + 115;
static constexpr int ITEM_Y = PANEL_Y + 158;
static constexpr int ICON_SIZE = 48;
static constexpr int ICON_GAP = 12;
static constexpr int BUTTON_W = 160;
static constexpr int BUTTON_H = 64;
static constexpr int BUTTON_GAP = 20;
static constexpr int BUTTON_Y = PANEL_Y + 222;
static constexpr int ACCEPT_X = PANEL_X + (PANEL_W - 2 * BUTTON_W - BUTTON_GAP) / 2;
static constexpr int REFUSE_X = ACCEPT_X + BUTTON_W + BUTTON_GAP;

GiftOfferWindow::GiftOfferWindow(SDL2pp::Renderer& renderer, AudioPlayer& audio):
        renderer(renderer),
        audio(audio),
        catalog(renderer),
        title_text(renderer, FONT_PATH, TITLE_FONT_SIZE),
        body_text(renderer, FONT_PATH, BODY_FONT_SIZE),
        button_text(renderer, FONT_PATH, BUTTON_FONT_SIZE),
        panel(renderer, PANEL_PATH, PANEL_SLICE, PANEL_BORDER),
        title_frame(renderer, TITLE_FRAME_PATH, TITLE_FRAME_SLICE, TITLE_FRAME_BORDER),
        button_image(renderer, BUTTON_PATH),
        button_hover_image(MenuButton::make_hover_image(renderer, BUTTON_PATH)),
        title(title_text.render("¡REGALO!", DARK_BROWN)),
        sender_line(),
        amount_line(),
        accept_button(renderer, button_image, button_hover_image,
                      button_text.render("ACEPTAR", DARK_BROWN),
                      SDL2pp::Rect(ACCEPT_X, BUTTON_Y, BUTTON_W, BUTTON_H)),
        refuse_button(renderer, button_image, button_hover_image,
                      button_text.render("RECHAZAR", DARK_BROWN),
                      SDL2pp::Rect(REFUSE_X, BUTTON_Y, BUTTON_W, BUTTON_H)),
        item(),
        current_gift(0),
        opened(false),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor) {}

void GiftOfferWindow::open(const GiftOfferDTO& offer) {
    opened = true;
    current_gift = offer.gift_id;
    item = offer.item.info;
    sender_line = body_text.render(offer.from + " te ofrece:", WHITE);
    amount_line = body_text.render("x" + std::to_string(offer.item.amount), WHITE);

    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    update_hover(x, y);
}

void GiftOfferWindow::close() {
    opened = false;
    SDL_SetCursor(SDL_GetDefaultCursor());
}

bool GiftOfferWindow::is_open() const { return opened; }

uint16_t GiftOfferWindow::gift_id() const { return current_gift; }

std::optional<AnswerGiftDTO> GiftOfferWindow::handle_event(const SDL_Event& event) {
    if (event.type == SDL_MOUSEMOTION) {
        update_hover(event.motion.x, event.motion.y);
        return std::nullopt;
    }
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT) {
        return std::nullopt;
    }
    if (accept_button.contains(event.button.x, event.button.y)) {
        audio.play_click();
        return AnswerGiftDTO(current_gift, AnswerType::ACCEPT);
    }
    if (refuse_button.contains(event.button.x, event.button.y)) {
        audio.play_click();
        return AnswerGiftDTO(current_gift, AnswerType::REFUSE);
    }
    return std::nullopt;
}

void GiftOfferWindow::draw() {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, SHADE_ALPHA);
    renderer.FillRect(SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    panel.draw(SDL2pp::Rect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H));
    draw_title();
    if (sender_line) {
        draw_centered(*sender_line, SENDER_Y);
    }
    draw_item();
    accept_button.draw();
    refuse_button.draw();
}

// private methods

void GiftOfferWindow::update_hover(int x, int y) {
    const bool over_accept = accept_button.contains(x, y);
    const bool over_refuse = refuse_button.contains(x, y);
    accept_button.set_hovered(over_accept);
    refuse_button.set_hovered(over_refuse);
    SDL_SetCursor((over_accept || over_refuse) ? hand_cursor.get() : SDL_GetDefaultCursor());
}

void GiftOfferWindow::draw_centered(SDL2pp::Texture& texture, int y) {
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect((WINDOW_WIDTH - texture.GetWidth()) / 2, y, texture.GetWidth(),
                               texture.GetHeight()));
}

void GiftOfferWindow::draw_title() {
    const int frame_w = title.GetWidth() + 2 * TITLE_PADDING_X;
    const int frame_h = title.GetHeight() + 2 * TITLE_PADDING_Y;
    const int frame_x = (WINDOW_WIDTH - frame_w) / 2;
    title_frame.draw(SDL2pp::Rect(frame_x, TITLE_Y, frame_w, frame_h));
    renderer.Copy(title, SDL2pp::NullOpt,
                  SDL2pp::Rect(frame_x + TITLE_PADDING_X, TITLE_Y + TITLE_PADDING_Y,
                               title.GetWidth(), title.GetHeight()));
}

void GiftOfferWindow::draw_item() {
    if (!amount_line) {
        return;
    }
    const int row_width = ICON_SIZE + ICON_GAP + amount_line->GetWidth();
    const int row_x = (WINDOW_WIDTH - row_width) / 2;

    const std::optional<ItemCatalog::Sprite> sprite = catalog.sprite(item);
    if (sprite) {
        const int longest_side = std::max(sprite->source.w, sprite->source.h);
        const int width = sprite->source.w * ICON_SIZE / longest_side;
        const int height = sprite->source.h * ICON_SIZE / longest_side;
        renderer.Copy(*sprite->texture, sprite->source,
                      SDL2pp::Rect(row_x + (ICON_SIZE - width) / 2,
                                   ITEM_Y + (ICON_SIZE - height) / 2, width, height));
    }
    renderer.Copy(*amount_line, SDL2pp::NullOpt,
                  SDL2pp::Rect(row_x + ICON_SIZE + ICON_GAP,
                               ITEM_Y + (ICON_SIZE - amount_line->GetHeight()) / 2,
                               amount_line->GetWidth(), amount_line->GetHeight()));
}
