#include "game/inventory_window.h"

#include <algorithm>
#include <string>

#include "game/ui/text_renderer.h"

#include "window_size.h"

// paths
static constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
static constexpr const char* HOTBAR_PATH = ASSETS_DIR "/ui/hotbar.png";
static constexpr const char* SLOTS_PATH = ASSETS_DIR "/ui/inventory_slots.png";
static constexpr const char* TITLE_FRAME_PATH = ASSETS_DIR "/ui/title_frame.png";

// colors
static constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};
static constexpr SDL_Color SLOT_SELECTED = {200, 30, 30, 255};
static constexpr SDL_Color HOVER_FILL = {255, 255, 255, 70};
static constexpr SDL_Color OVERLAY_COLOR = {0, 0, 0, 150};

// sprite
static constexpr int SPRITE_BORDER = 12;
static constexpr int SLOT_SIZE = 48;
static constexpr int FULL_COLUMNS = 10;
static constexpr int FULL_SLOTS = 30;
static constexpr int PICKED_THICKNESS = 2;

// iconos
static constexpr int ICON_MAX_SIZE = 36;
static constexpr int ICON_SCALE = 2;

// titulo
static constexpr int TITLE_FONT_SIZE = 32;
static constexpr int TITLE_FRAME_SLICE = 48;
static constexpr int TITLE_FRAME_BORDER = 12;
static constexpr int TITLE_PADDING_X = 40;
static constexpr int TITLE_PADDING_Y = 14;
static constexpr int TITLE_GAP = 12;

// cantidades
static constexpr int AMOUNT_FONT_SIZE = 16;
static constexpr int MAX_AMOUNT = 50;
static constexpr int AMOUNT_PADDING = 3;

InventoryWindow::InventoryWindow(SDL2pp::Renderer& renderer):
        renderer(renderer),
        catalog(renderer),
        hotbar_sprite(renderer, HOTBAR_PATH),
        slots_sprite(renderer, SLOTS_PATH),
        title_frame(renderer, TITLE_FRAME_PATH, TITLE_FRAME_SLICE, TITLE_FRAME_BORDER),
        title(TextRenderer(renderer, FONT_PATH, TITLE_FONT_SIZE).render("INVENTARIO", DARK_BROWN)),
        amounts(),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor),
        opened(false),
        picked(),
        hovered() {
    TextRenderer amount_text(renderer, FONT_PATH, AMOUNT_FONT_SIZE);
    amounts.reserve(MAX_AMOUNT + 1);
    for (int amount = 0; amount <= MAX_AMOUNT; ++amount) {
        amounts.push_back(amount_text.render(std::to_string(amount), DARK_BROWN));
    }
}

void InventoryWindow::open() { opened = true; }

void InventoryWindow::close() {
    opened = false;
    picked.reset();
    hovered.reset();
    SDL_SetCursor(SDL_GetDefaultCursor());
}

bool InventoryWindow::is_open() const { return opened; }

std::optional<SwapSlotsDTO> InventoryWindow::handle_event(const SDL_Event& event,
                                                          const Inventory& inventory) {
    switch (event.type) {
        case SDL_KEYDOWN:
            if (event.key.repeat == 0 &&
                (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_e)) {
                close();
            }
            break;
        case SDL_MOUSEMOTION:
            update_hover(event.motion.x, event.motion.y, visible_slots(inventory));
            break;
        case SDL_MOUSEBUTTONDOWN:
            if (event.button.button == SDL_BUTTON_LEFT) {
                return press(event.button.x, event.button.y, inventory);
            }
            break;
        default:
            break;
    }
    return std::nullopt;
}

void InventoryWindow::draw(const Inventory& inventory) {
    const int slot_total = visible_slots(inventory);
    const SDL2pp::Rect area = sprite_rect(slot_total);

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    fill(OVERLAY_COLOR, SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    const bool is_full = slot_total == FULL_SLOTS;
    SDL2pp::Texture& sprite = is_full ? slots_sprite : hotbar_sprite;
    renderer.Copy(sprite, SDL2pp::NullOpt, area);
    draw_title(area.y);

    for (int i = 0; i < slot_total; ++i) {
        draw_slot(i, inventory, slot_total);
    }
}

// private methods

int InventoryWindow::visible_slots(const Inventory& inventory) {
    return inventory.slot_count() > Inventory::HOTBAR_SLOTS ? FULL_SLOTS : Inventory::HOTBAR_SLOTS;
}

int InventoryWindow::columns_for(int slot_total) {
    return slot_total > Inventory::HOTBAR_SLOTS ? FULL_COLUMNS : Inventory::HOTBAR_SLOTS;
}

SDL2pp::Rect InventoryWindow::sprite_rect(int slot_total) {
    const int columns = columns_for(slot_total);
    const int rows = (slot_total + columns - 1) / columns;
    const int width = 2 * SPRITE_BORDER + columns * SLOT_SIZE;
    const int height = 2 * SPRITE_BORDER + rows * SLOT_SIZE;
    return SDL2pp::Rect((WINDOW_WIDTH - width) / 2, (WINDOW_HEIGHT - height) / 2, width, height);
}

SDL2pp::Rect InventoryWindow::slot_rect(int index, int slot_total) {
    const int columns = columns_for(slot_total);
    const SDL2pp::Rect area = sprite_rect(slot_total);
    return SDL2pp::Rect(area.x + SPRITE_BORDER + (index % columns) * SLOT_SIZE,
                        area.y + SPRITE_BORDER + (index / columns) * SLOT_SIZE, SLOT_SIZE,
                        SLOT_SIZE);
}

std::optional<int> InventoryWindow::slot_at(int x, int y, int slot_total) {
    const SDL_Point point = {x, y};
    for (int i = 0; i < slot_total; ++i) {
        const SDL2pp::Rect cell = slot_rect(i, slot_total);
        if (SDL_PointInRect(&point, &cell)) {
            return i;
        }
    }
    return std::nullopt;
}

void InventoryWindow::fill(SDL_Color color, const SDL2pp::Rect& area) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(area);
}

void InventoryWindow::draw_border(SDL_Color color, const SDL2pp::Rect& cell, int thickness) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    for (int i = 0; i < thickness; ++i) {
        renderer.DrawRect(SDL2pp::Rect(cell.x + i, cell.y + i, cell.w - 2 * i, cell.h - 2 * i));
    }
}

void InventoryWindow::draw_title(int sprite_y) {
    const int frame_w = title.GetWidth() + 2 * TITLE_PADDING_X;
    const int frame_h = title.GetHeight() + 2 * TITLE_PADDING_Y;
    const int frame_x = (WINDOW_WIDTH - frame_w) / 2;
    const int frame_y = sprite_y - frame_h - TITLE_GAP;
    title_frame.draw(SDL2pp::Rect(frame_x, frame_y, frame_w, frame_h));
    renderer.Copy(title, SDL2pp::NullOpt,
                  SDL2pp::Rect(frame_x + TITLE_PADDING_X, frame_y + TITLE_PADDING_Y,
                               title.GetWidth(), title.GetHeight()));
}

void InventoryWindow::draw_slot(int index, const Inventory& inventory, int slot_total) {
    const SDL2pp::Rect cell = slot_rect(index, slot_total);
    if (hovered == index) {
        fill(HOVER_FILL, cell);
    }
    if (picked == index) {
        draw_border(SLOT_SELECTED, cell, PICKED_THICKNESS);
    }

    const SlotInfo slot = inventory.slot(index);
    draw_icon(slot.info, cell);
    draw_amount(slot.amount, cell);
}

void InventoryWindow::draw_icon(const ItemInfo& item, const SDL2pp::Rect& cell) {
    const std::optional<ItemCatalog::Sprite> sprite = catalog.sprite(item);
    if (!sprite) {
        return;
    }
    const int longest_side = std::max(sprite->source.w, sprite->source.h);
    const int target_side = std::min(longest_side * ICON_SCALE, ICON_MAX_SIZE);
    const int w = sprite->source.w * target_side / longest_side;
    const int h = sprite->source.h * target_side / longest_side;
    renderer.Copy(*sprite->texture, sprite->source,
                  SDL2pp::Rect(cell.x + (cell.w - w) / 2, cell.y + (cell.h - h) / 2, w, h));
}

void InventoryWindow::draw_amount(uint8_t amount, const SDL2pp::Rect& cell) {
    if (amount <= 1 || amount > MAX_AMOUNT) {
        return;
    }
    SDL2pp::Texture& number = amounts[amount];
    renderer.Copy(number, SDL2pp::NullOpt,
                  SDL2pp::Rect(cell.x + cell.w - number.GetWidth() - AMOUNT_PADDING,
                               cell.y + cell.h - number.GetHeight() - AMOUNT_PADDING,
                               number.GetWidth(), number.GetHeight()));
}

void InventoryWindow::update_hover(int x, int y, int slot_total) {
    hovered = slot_at(x, y, slot_total);
    SDL_SetCursor(hovered ? hand_cursor.get() : SDL_GetDefaultCursor());
}

std::optional<SwapSlotsDTO> InventoryWindow::press(int x, int y, const Inventory& inventory) {
    const std::optional<int> clicked = slot_at(x, y, visible_slots(inventory));
    if (!clicked) {
        return std::nullopt;
    }

    // Primer clic: se elige el slot de origen, que tiene que tener algo.
    if (!picked) {
        if (inventory.slot(*clicked).amount > 0) {
            picked = clicked;
        }
        return std::nullopt;
    }

    // Segundo clic: sobre el mismo slot cancela y sobre otro intercambia.
    const int first = *picked;
    picked.reset();
    if (first == *clicked) {
        return std::nullopt;
    }
    return SwapSlotsDTO(static_cast<ClientOp::SlotIDX>(first),
                        static_cast<ClientOp::SlotIDX>(*clicked));
}
