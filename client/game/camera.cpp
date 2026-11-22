#include "game/camera.h"

#include <algorithm>

Camera::Camera(int view_w, int view_h): view_w(view_w), view_h(view_h), pos_x(0), pos_y(0) {}

void Camera::center_on(int x, int y, int world_w, int world_h) {
    pos_x = std::clamp(x - view_w / 2, 0, std::max(0, world_w - view_w));
    pos_y = std::clamp(y - view_h / 2, 0, std::max(0, world_h - view_h));
}

int Camera::x() const { return pos_x; }

int Camera::y() const { return pos_y; }

int Camera::view_width() const { return view_w; }

int Camera::view_height() const { return view_h; }
