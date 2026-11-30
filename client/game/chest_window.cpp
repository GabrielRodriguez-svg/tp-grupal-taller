#include "game/chest_window.h"

#include <algorithm>

#include "game/ui/text_renderer.h"

#include "window_size.h"

static constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
static constexpr const char* FRAME_PATH = ASSETS_DIR "/ui/title_frame.png";

static constexpr SDL_Color LABEL_COLOR = {255, 255, 255, 255};
static constexpr SDL_Color OVERLAY_COLOR = {0, 0, 0, 150};

static constexpr int FRAME_SLICE = 48;
static constexpr int FRAME_BORDER = 12;
static constexpr int LABEL_FONT_SIZE = 24;
static constexpr int LABEL_GAP = 4;
static constexpr int LABEL_SPACE = 32;
static constexpr int PANEL_GAP = 8;
static constexpr int FULL_COLUMNS = 10;
static constexpr uint8_t ONE_UNIT = 1;

ChestWindow::ChestWindow(SDL2pp::Renderer& renderer):
        renderer(renderer),
        slot_grid(renderer),
        frame(renderer, FRAME_PATH, FRAME_SLICE, FRAME_BORDER),
        chest_label(
                TextRenderer(renderer, FONT_PATH, LABEL_FONT_SIZE).render("COFRE", LABEL_COLOR)),
        inventory_label(TextRenderer(renderer, FONT_PATH, LABEL_FONT_SIZE)
                                .render("INVENTARIO", LABEL_COLOR)),
        hand_cursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND), SDL_FreeCursor),
        opened(false),
        hovered() {}

void ChestWindow::open() { opened = true; }

void ChestWindow::close() {
    opened = false;
    hovered.reset();
    SDL_SetCursor(SDL_GetDefaultCursor());
}

bool ChestWindow::is_open() const { return opened; }

std::optional<ChestTransferDTO> ChestWindow::handle_event(const SDL_Event& event,
                                                          const Inventory& inventory,
                                                          const ChestContentDTO& chest) {
    switch (event.type) {
        case SDL_KEYDOWN:
            if (event.key.repeat == 0 &&
                (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_e)) {
                close();
            }
            break;
        case SDL_MOUSEMOTION:
            update_hover(event.motion.x, event.motion.y, layouts(inventory, chest));
            break;
        case SDL_MOUSEBUTTONDOWN:
            return press(event.button, inventory, chest);
        default:
            break;
    }
    return std::nullopt;
}

void ChestWindow::draw(const Inventory& inventory, const ChestContentDTO& chest) {
    const Layouts placed = layouts(inventory, chest);

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(OVERLAY_COLOR.r, OVERLAY_COLOR.g, OVERLAY_COLOR.b, OVERLAY_COLOR.a);
    renderer.FillRect(SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));

    frame.draw(placed.chest.frame());
    draw_label(chest_label, placed.chest.frame());
    for (int i = 0; i < static_cast<int>(chest.items_in_chest.size()); ++i) {
        slot_grid.draw_slot(placed.chest, i, chest.items_in_chest[i], is_hovered(true, i));
    }

    frame.draw(placed.inventory.frame());
    draw_label(inventory_label, placed.inventory.frame());
    for (int i = 0; i < inventory.slot_count(); ++i) {
        slot_grid.draw_slot(placed.inventory, i, inventory.slot(i), is_hovered(false, i));
    }
}

// private methods

int ChestWindow::columns_for(int slot_count) {
    return slot_count > Inventory::HOTBAR_SLOTS ? FULL_COLUMNS : std::max(slot_count, 1);
}

ChestWindow::Layouts ChestWindow::layouts(const Inventory& inventory,
                                          const ChestContentDTO& chest) {
    const int chest_slots = static_cast<int>(chest.items_in_chest.size());
    const int chest_columns = columns_for(chest_slots);
    const int inventory_slots = inventory.slot_count();
    const int inventory_columns = columns_for(inventory_slots);

    const int chest_height = SlotLayout::height_of(chest_columns, chest_slots);
    const int inventory_height = SlotLayout::height_of(inventory_columns, inventory_slots);
    const int total = 2 * LABEL_SPACE + chest_height + PANEL_GAP + inventory_height;

    const int chest_y = (WINDOW_HEIGHT - total) / 2 + LABEL_SPACE;
    const int inventory_y = chest_y + chest_height + PANEL_GAP + LABEL_SPACE;
    const int chest_x = (WINDOW_WIDTH - SlotLayout::width_of(chest_columns)) / 2;
    const int inventory_x = (WINDOW_WIDTH - SlotLayout::width_of(inventory_columns)) / 2;

    return Layouts{SlotLayout(chest_x, chest_y, chest_columns, chest_slots),
                   SlotLayout(inventory_x, inventory_y, inventory_columns, inventory_slots)};
}

std::optional<ChestWindow::SlotRef> ChestWindow::slot_under(int x, int y, const Layouts& placed) {
    if (const std::optional<int> in_chest = placed.chest.slot_at(x, y)) {
        return SlotRef{true, *in_chest};
    }
    if (const std::optional<int> in_inventory = placed.inventory.slot_at(x, y)) {
        return SlotRef{false, *in_inventory};
    }
    return std::nullopt;
}

bool ChestWindow::is_hovered(bool in_chest, int index) const {
    return hovered && hovered->in_chest == in_chest && hovered->index == index;
}

void ChestWindow::draw_label(SDL2pp::Texture& label, const SDL2pp::Rect& panel) {
    renderer.Copy(label, SDL2pp::NullOpt,
                  SDL2pp::Rect(panel.x, panel.y - label.GetHeight() - LABEL_GAP, label.GetWidth(),
                               label.GetHeight()));
}

void ChestWindow::update_hover(int x, int y, const Layouts& placed) {
    hovered = slot_under(x, y, placed);
    SDL_SetCursor(hovered ? hand_cursor.get() : SDL_GetDefaultCursor());
}

std::optional<ChestTransferDTO> ChestWindow::press(const SDL_MouseButtonEvent& click,
                                                   const Inventory& inventory,
                                                   const ChestContentDTO& chest) {
    if (click.button != SDL_BUTTON_LEFT && click.button != SDL_BUTTON_RIGHT) {
        return std::nullopt;
    }
    const std::optional<SlotRef> target = slot_under(click.x, click.y, layouts(inventory, chest));
    if (!target) {
        return std::nullopt;
    }

    const SlotInfo slot =
            target->in_chest ? chest.items_in_chest[target->index] : inventory.slot(target->index);
    if (slot.amount == 0) {
        return std::nullopt;
    }
    const uint8_t amount = click.button == SDL_BUTTON_LEFT ? slot.amount : ONE_UNIT;
    return ChestTransferDTO(chest.x_tile_position, chest.y_tile_position, target->in_chest,
                            static_cast<ClientOp::SlotIDX>(target->index), amount);
}
