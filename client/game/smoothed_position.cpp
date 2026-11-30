#include "game/smoothed_position.h"

#include <algorithm>
#include <cmath>

#include "game/zone_renderer.h"

// Tiempo en el que se cubre casi todo el camino hacia el objetivo: dos ticks del servidor (33 ms).
static constexpr double SMOOTHING_MS = 66.0;
static constexpr double TELEPORT_DISTANCE = ZoneRenderer::TILE_SIZE * 2;

SmoothedPosition::SmoothedPosition(int x, int y): current_x(x), current_y(y) {}

void SmoothedPosition::follow(int target_x, int target_y, double elapsed_ms) {
    const double distance_x = target_x - current_x;
    const double distance_y = target_y - current_y;

    if (std::hypot(distance_x, distance_y) > TELEPORT_DISTANCE) {
        current_x = target_x;
        current_y = target_y;
        return;
    }

    const double share = std::min(1.0, elapsed_ms / SMOOTHING_MS);
    current_x += distance_x * share;
    current_y += distance_y * share;
}

int SmoothedPosition::x() const { return static_cast<int>(std::lround(current_x)); }

int SmoothedPosition::y() const { return static_cast<int>(std::lround(current_y)); }
