#include "slider.h"

#include <algorithm>

namespace {
constexpr SDL_Color TEXT_COLOR = {255, 235, 205, 255};
constexpr SDL_Color TRACK_BORDER_COLOR = {139, 69, 19, 255};
constexpr SDL_Color TRACK_COLOR = {86, 22, 12, 255};
constexpr SDL_Color FILL_COLOR = {179, 85, 0, 255};
constexpr SDL_Color HANDLE_BORDER_COLOR = {86, 22, 12, 255};
constexpr SDL_Color HANDLE_COLOR = {233, 170, 68, 255};

constexpr int MAX_PERCENT = 100;
constexpr int TRACK_H = 10;
constexpr int TRACK_BORDER = 3;
constexpr int HANDLE_W = 14;
constexpr int HANDLE_H = 24;
constexpr int HANDLE_BORDER = 2;
constexpr int LABEL_GAP = 6;
}  // namespace

Slider::Slider(SDL2pp::Renderer& renderer, TextRenderer& text_renderer,
               const std::string& label_text, const SDL2pp::Rect& bounds):
        renderer(renderer),
        text_renderer(text_renderer),
        label(text_renderer.render(label_text, TEXT_COLOR)),
        value_text(text_renderer.render("0%", TEXT_COLOR)),
        bounds(bounds),
        current_percent(0),
        dragging(false) {}

int Slider::percent_at(int x) const {
    const int offset = std::clamp(x - bounds.x, 0, bounds.w);
    return offset * MAX_PERCENT / bounds.w;
}

void Slider::fill(const SDL_Color& color, const SDL2pp::Rect& area) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(area);
}

bool Slider::contains(int x, int y) const {
    return x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h;
}

int Slider::percent() const { return current_percent; }

void Slider::set_percent(int percent) {
    const int clamped = std::clamp(percent, 0, MAX_PERCENT);
    if (clamped == current_percent) {
        return;
    }
    current_percent = clamped;
    value_text = text_renderer.render(std::to_string(current_percent) + "%", TEXT_COLOR);
}

bool Slider::press(int x, int y) {
    if (!contains(x, y)) {
        return false;
    }
    dragging = true;
    set_percent(percent_at(x));
    return true;
}

bool Slider::drag_to(int x) {
    if (!dragging) {
        return false;
    }
    const int previous = current_percent;
    set_percent(percent_at(x));
    return current_percent != previous;
}

bool Slider::release() {
    const bool was_dragging = dragging;
    dragging = false;
    return was_dragging;
}

void Slider::draw() {
    const int track_y = bounds.y + (bounds.h - TRACK_H) / 2;
    const int filled_w = bounds.w * current_percent / MAX_PERCENT;

    fill(TRACK_BORDER_COLOR, SDL2pp::Rect(bounds.x - TRACK_BORDER, track_y - TRACK_BORDER,
                                          bounds.w + 2 * TRACK_BORDER, TRACK_H + 2 * TRACK_BORDER));
    fill(TRACK_COLOR, SDL2pp::Rect(bounds.x, track_y, bounds.w, TRACK_H));
    fill(FILL_COLOR, SDL2pp::Rect(bounds.x, track_y, filled_w, TRACK_H));

    const int handle_x = bounds.x + filled_w - HANDLE_W / 2;
    const int handle_y = bounds.y + (bounds.h - HANDLE_H) / 2;
    fill(HANDLE_BORDER_COLOR,
         SDL2pp::Rect(handle_x - HANDLE_BORDER, handle_y - HANDLE_BORDER,
                      HANDLE_W + 2 * HANDLE_BORDER, HANDLE_H + 2 * HANDLE_BORDER));
    fill(HANDLE_COLOR, SDL2pp::Rect(handle_x, handle_y, HANDLE_W, HANDLE_H));

    const int text_y = bounds.y - label.GetHeight() - LABEL_GAP;
    renderer.Copy(label, SDL2pp::NullOpt,
                  SDL2pp::Rect(bounds.x, text_y, label.GetWidth(), label.GetHeight()));
    renderer.Copy(value_text, SDL2pp::NullOpt,
                  SDL2pp::Rect(bounds.x + bounds.w - value_text.GetWidth(), text_y,
                               value_text.GetWidth(), value_text.GetHeight()));
}
