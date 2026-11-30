#include "game/slot_grid.h"

#include <algorithm>
#include <string>

#include "game/ui/text_renderer.h"

static constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";

static constexpr SDL_Color DARK_BROWN = {107, 36, 16, 255};
static constexpr SDL_Color HOVER_FILL = {255, 255, 255, 70};
static constexpr SDL_Color SLOT_FILL = {0, 0, 0, 60};

static constexpr int ICON_MAX_SIZE = 36;
static constexpr int ICON_SCALE = 2;

static constexpr int AMOUNT_FONT_SIZE = 16;
static constexpr int MAX_AMOUNT = 50;
static constexpr int AMOUNT_PADDING = 3;

SlotGrid::SlotGrid(SDL2pp::Renderer& renderer): renderer(renderer), catalog(renderer), amounts() {
    TextRenderer amount_text(renderer, FONT_PATH, AMOUNT_FONT_SIZE);
    amounts.reserve(MAX_AMOUNT + 1);
    for (int amount = 0; amount <= MAX_AMOUNT; ++amount) {
        amounts.push_back(amount_text.render(std::to_string(amount), DARK_BROWN));
    }
}

void SlotGrid::draw_slot(const SlotLayout& layout, int index, const SlotInfo& slot, bool hovered) {
    const SDL2pp::Rect cell = layout.cell(index);
    fill(SLOT_FILL, cell);
    if (hovered) {
        fill(HOVER_FILL, cell);
    }
    draw_icon(slot.info, cell);
    draw_amount(slot.amount, cell);
}

// private methods

void SlotGrid::fill(SDL_Color color, const SDL2pp::Rect& area) {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(area);
}

void SlotGrid::draw_icon(const ItemInfo& item, const SDL2pp::Rect& cell) {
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

void SlotGrid::draw_amount(uint8_t amount, const SDL2pp::Rect& cell) {
    if (amount <= 1 || amount > MAX_AMOUNT) {
        return;
    }
    SDL2pp::Texture& number = amounts[amount];
    renderer.Copy(number, SDL2pp::NullOpt,
                  SDL2pp::Rect(cell.x + cell.w - number.GetWidth() - AMOUNT_PADDING,
                               cell.y + cell.h - number.GetHeight() - AMOUNT_PADDING,
                               number.GetWidth(), number.GetHeight()));
}
