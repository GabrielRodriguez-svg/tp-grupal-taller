#include "game/draw_queue.h"

#include <algorithm>
#include <utility>

void DrawQueue::add(int y, std::function<void()> draw) { items.push_back({y, std::move(draw)}); }

void DrawQueue::draw_all() {
    std::stable_sort(items.begin(), items.end(),
                     [](const Item& a, const Item& b) { return a.y < b.y; });
    for (const Item& item: items) {
        item.draw();
    }
    items.clear();
}
