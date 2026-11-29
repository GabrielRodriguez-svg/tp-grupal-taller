#include "game/community_center_window.h"

#include <algorithm>
#include <string>
#include <utility>

#include "window_size.h"

static constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
static constexpr const char* PANEL_PATH = ASSETS_DIR "/ui/panel.png";
static constexpr const char* BUTTON_PATH = ASSETS_DIR "/ui/button.png";
static constexpr const char* TITLE_FRAME_PATH = ASSETS_DIR "/ui/title_frame.png";

static constexpr SDL_Color WHITE = {255, 255, 255, 255};
static constexpr SDL_Color CREAM = {255, 230, 180, 255};
static constexpr SDL_Color GREEN = {130, 235, 130, 255};
static constexpr SDL_Color AMBER = {255, 200, 80, 255};
static constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};

static constexpr uint8_t SHADE_ALPHA = 170;
static constexpr int TITLE_FRAME_SLICE = 48;
static constexpr int TITLE_FRAME_BORDER = 12;
static constexpr int TITLE_PADDING_X = 30;
static constexpr int TITLE_PADDING_Y = 14;
static constexpr int TITLE_FONT_SIZE = 28;
static constexpr int NAME_FONT_SIZE = 22;
static constexpr int SMALL_FONT_SIZE = 16;
static constexpr int BUTTON_FONT_SIZE = 20;
static constexpr int PANEL_SLICE = 70;
static constexpr int PANEL_BORDER = 40;
static constexpr int PANEL_W = 780;
static constexpr int PANEL_H = 520;
static constexpr int PANEL_X = (WINDOW_WIDTH - PANEL_W) / 2;
static constexpr int PANEL_Y = (WINDOW_HEIGHT - PANEL_H) / 2;
static constexpr int TITLE_Y = PANEL_Y + 28;
static constexpr int LEFT_X = PANEL_X + 60;
static constexpr int RIGHT_X = PANEL_X + PANEL_W - 60;
static constexpr int ROWS_Y = PANEL_Y + 95;
static constexpr int ROW_HEIGHT = 52;
static constexpr int REQUIREMENT_OFFSET = 26;
static constexpr int ROW_ICON_SIZE = 32;
static constexpr int ROW_ICON_TOP = 5;
static constexpr int TEXT_OFFSET = ROW_ICON_SIZE + 12;

static constexpr int ITEM_ROW_Y = PANEL_Y + 370;
static constexpr int COINS_ROW_Y = PANEL_Y + 430;
static constexpr int CONTROL_H = 44;
static constexpr int ICON_SIZE = 44;
static constexpr int STEP_BUTTON_W = 44;
static constexpr int MINUS_X = LEFT_X + 60;
static constexpr int AMOUNT_X = MINUS_X + STEP_BUTTON_W + 6;
static constexpr int AMOUNT_W = 50;
static constexpr int PLUS_X = AMOUNT_X + AMOUNT_W + 6;
static constexpr int DONATE_X = PLUS_X + STEP_BUTTON_W + 20;
static constexpr int DONATE_W = 200;
static constexpr int COINS_BUTTONS_X = LEFT_X + 130;
static constexpr int COINS_BUTTON_W = 120;
static constexpr int COINS_BUTTON_GAP = 10;

static constexpr uint32_t SMALL_DONATION = 100;
static constexpr uint32_t MEDIUM_DONATION = 1000;
static constexpr uint32_t LARGE_DONATION = 10000;

struct SetInfo {
    SetType type;
    const char* icon;
    const char* name;
    const char* requirement;
};

static constexpr SetInfo SETS[] = {
        {SetType::CROP_SET, "crops.png", "Cultivos",
         "3 frutillas, 3 cebollas, 3 papas y 3 calabazas de calidad increíble o perfecta"},
        {SetType::METALS_SET, "metals.png", "Metales",
         "10 de carbón, 7 de lapislázuli, 5 de plata y 3 de oro"},
        {SetType::ANIMAL_SET, "animals.png", "Productos animales", "5 tarros de leche y 10 huevos"},
        {SetType::FIGHT_SET, "fight.png", "Pelea",
         "Vencer a 3 esqueletos, 2 vampiros y 4 orcos; sobrevivir a una calavera sin daño"},
        {SetType::MONEY_SET, "money.png", "Dinero", "Donar 10.000 monedas de oro"},
};

CommunityCenterWindow::SetRow::SetRow(SetType type, SDL2pp::Texture&& icon, SDL2pp::Texture&& name,
                                      SDL2pp::Texture&& requirement):
        type(type),
        icon(std::move(icon)),
        name(std::move(name)),
        requirement(std::move(requirement)) {}

CommunityCenterWindow::CommunityCenterWindow(SDL2pp::Renderer& renderer, AudioPlayer& audio):
        renderer(renderer),
        audio(audio),
        icons(renderer),
        title_text(renderer, FONT_PATH, TITLE_FONT_SIZE),
        name_text(renderer, FONT_PATH, NAME_FONT_SIZE),
        small_text(renderer, FONT_PATH, SMALL_FONT_SIZE),
        button_text(renderer, FONT_PATH, BUTTON_FONT_SIZE),
        panel(renderer, PANEL_PATH, PANEL_SLICE, PANEL_BORDER),
        title_frame(renderer, TITLE_FRAME_PATH, TITLE_FRAME_SLICE, TITLE_FRAME_BORDER),
        button_image(renderer, BUTTON_PATH),
        button_hover_image(MenuButton::make_hover_image(renderer, BUTTON_PATH)),
        title(title_text.render("CENTRO COMUNITARIO", DARK_BROWN)),
        done_label(name_text.render("COMPLETO", GREEN)),
        pending_label(name_text.render("PENDIENTE", AMBER)),
        coins_label(name_text.render("Monedas:", WHITE)),
        rows(),
        amount_label(),
        minus_button(renderer, button_image, button_hover_image,
                     button_text.render("-", DARK_BROWN),
                     SDL2pp::Rect(MINUS_X, ITEM_ROW_Y, STEP_BUTTON_W, CONTROL_H)),
        plus_button(renderer, button_image, button_hover_image, button_text.render("+", DARK_BROWN),
                    SDL2pp::Rect(PLUS_X, ITEM_ROW_Y, STEP_BUTTON_W, CONTROL_H)),
        donate_button(renderer, button_image, button_hover_image,
                      button_text.render("DONAR ÍTEM", DARK_BROWN),
                      SDL2pp::Rect(DONATE_X, ITEM_ROW_Y, DONATE_W, CONTROL_H)),
        coins_small(renderer, button_image, button_hover_image,
                    button_text.render("100", DARK_BROWN),
                    SDL2pp::Rect(COINS_BUTTONS_X, COINS_ROW_Y, COINS_BUTTON_W, CONTROL_H)),
        coins_medium(renderer, button_image, button_hover_image,
                     button_text.render("1.000", DARK_BROWN),
                     SDL2pp::Rect(COINS_BUTTONS_X + COINS_BUTTON_W + COINS_BUTTON_GAP, COINS_ROW_Y,
                                  COINS_BUTTON_W, CONTROL_H)),
        coins_large(renderer, button_image, button_hover_image,
                    button_text.render("10.000", DARK_BROWN),
                    SDL2pp::Rect(COINS_BUTTONS_X + 2 * (COINS_BUTTON_W + COINS_BUTTON_GAP),
                                 COINS_ROW_Y, COINS_BUTTON_W, CONTROL_H)),
        amount(1),
        shown_amount(0),
        opened(false),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor) {
    for (const SetInfo& set: SETS) {
        rows.emplace_back(
                set.type,
                SDL2pp::Texture(renderer, std::string(ASSETS_DIR "/ui/center/") + set.icon),
                name_text.render(set.name, WHITE), small_text.render(set.requirement, CREAM));
    }
}

void CommunityCenterWindow::open() {
    opened = true;
    amount = 1;
    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    update_hover(x, y);
}

void CommunityCenterWindow::close() {
    opened = false;
    SDL_SetCursor(SDL_GetDefaultCursor());
}

bool CommunityCenterWindow::is_open() const { return opened; }

std::optional<CommunityCenterWindow::Donation> CommunityCenterWindow::handle_event(
        const SDL_Event& event, const GameState& state) {
    if (event.type == SDL_KEYDOWN &&
        (event.key.keysym.sym == SDLK_c || event.key.keysym.sym == SDLK_ESCAPE)) {
        close();
        return std::nullopt;
    }
    if (event.type == SDL_MOUSEMOTION) {
        update_hover(event.motion.x, event.motion.y);
        return std::nullopt;
    }
    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        return click_at(event.button.x, event.button.y, state);
    }
    return std::nullopt;
}

void CommunityCenterWindow::draw(const GameState& state) {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, SHADE_ALPHA);
    renderer.FillRect(SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    panel.draw(SDL2pp::Rect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H));
    draw_title();
    draw_rows(state);
    draw_donation_controls(state);
}

// private methods

void CommunityCenterWindow::update_hover(int x, int y) {
    const bool over_minus = minus_button.contains(x, y);
    const bool over_plus = plus_button.contains(x, y);
    const bool over_donate = donate_button.contains(x, y);
    const bool over_small = coins_small.contains(x, y);
    const bool over_medium = coins_medium.contains(x, y);
    const bool over_large = coins_large.contains(x, y);

    minus_button.set_hovered(over_minus);
    plus_button.set_hovered(over_plus);
    donate_button.set_hovered(over_donate);
    coins_small.set_hovered(over_small);
    coins_medium.set_hovered(over_medium);
    coins_large.set_hovered(over_large);

    const bool over_any =
            over_minus || over_plus || over_donate || over_small || over_medium || over_large;
    SDL_SetCursor(over_any ? hand_cursor.get() : SDL_GetDefaultCursor());
}

std::optional<CommunityCenterWindow::Donation> CommunityCenterWindow::click_at(
        int x, int y, const GameState& state) {
    const int selected = state.inventory().selected_slot();
    const int stack = state.inventory().slot(selected).amount;

    if (minus_button.contains(x, y)) {
        audio.play_click();
        amount = std::max(1, amount - 1);
    } else if (plus_button.contains(x, y)) {
        audio.play_click();
        amount = std::min(std::max(stack, 1), amount + 1);
    } else if (donate_button.contains(x, y) && stack > 0) {
        audio.play_click();
        const int to_donate = std::min(amount, stack);
        amount = 1;
        return Donation(DonateItemDTO(static_cast<ClientOp::SlotIDX>(selected),
                                      static_cast<uint8_t>(to_donate)));
    } else if (const auto coins = coins_at(x, y)) {
        audio.play_click();
        return Donation(DonateCoinsDTO(*coins));
    }
    return std::nullopt;
}

std::optional<uint32_t> CommunityCenterWindow::coins_at(int x, int y) const {
    if (coins_small.contains(x, y)) {
        return SMALL_DONATION;
    }
    if (coins_medium.contains(x, y)) {
        return MEDIUM_DONATION;
    }
    if (coins_large.contains(x, y)) {
        return LARGE_DONATION;
    }
    return std::nullopt;
}

void CommunityCenterWindow::refresh_amount_label() {
    if (amount_label && shown_amount == amount) {
        return;
    }
    shown_amount = amount;
    amount_label = name_text.render(std::to_string(amount), WHITE);
}

void CommunityCenterWindow::draw_at(SDL2pp::Texture& texture, int x, int y) {
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
}

void CommunityCenterWindow::draw_title() {
    const int frame_w = title.GetWidth() + 2 * TITLE_PADDING_X;
    const int frame_h = title.GetHeight() + 2 * TITLE_PADDING_Y;
    const int frame_x = (WINDOW_WIDTH - frame_w) / 2;
    title_frame.draw(SDL2pp::Rect(frame_x, TITLE_Y, frame_w, frame_h));
    draw_at(title, frame_x + TITLE_PADDING_X, TITLE_Y + TITLE_PADDING_Y);
}

void CommunityCenterWindow::draw_rows(const GameState& state) {
    int y = ROWS_Y;
    for (SetRow& row: rows) {
        renderer.Copy(row.icon, SDL2pp::NullOpt,
                      SDL2pp::Rect(LEFT_X, y + ROW_ICON_TOP, ROW_ICON_SIZE, ROW_ICON_SIZE));
        draw_at(row.name, LEFT_X + TEXT_OFFSET, y);
        draw_at(row.requirement, LEFT_X + TEXT_OFFSET, y + REQUIREMENT_OFFSET);

        SDL2pp::Texture* status = &pending_label;
        if (state.is_set_completed(row.type)) {
            status = &done_label;
        }
        draw_at(*status, RIGHT_X - status->GetWidth(), y);
        y += ROW_HEIGHT;
    }
}

void CommunityCenterWindow::draw_donation_controls(const GameState& state) {
    const int selected = state.inventory().selected_slot();
    const SlotInfo& slot = state.inventory().slot(selected);
    if (slot.amount > 0) {
        icons.draw(renderer, slot.info, SDL2pp::Rect(LEFT_X, ITEM_ROW_Y, ICON_SIZE, CONTROL_H));
    }

    amount = std::min(std::max(slot.amount, uint8_t(1)), static_cast<uint8_t>(amount));
    refresh_amount_label();
    draw_at(*amount_label, AMOUNT_X + (AMOUNT_W - amount_label->GetWidth()) / 2,
            ITEM_ROW_Y + (CONTROL_H - amount_label->GetHeight()) / 2);

    minus_button.draw();
    plus_button.draw();
    donate_button.draw();

    draw_at(coins_label, LEFT_X, COINS_ROW_Y + (CONTROL_H - coins_label.GetHeight()) / 2);
    coins_small.draw();
    coins_medium.draw();
    coins_large.draw();
}
