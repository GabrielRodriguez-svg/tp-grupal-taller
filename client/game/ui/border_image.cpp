#include "border_image.h"

#include <array>

BorderImage::BorderImage(SDL2pp::Renderer& renderer, const std::string& path, int slice,
                         int border):
        renderer(renderer), image(renderer, path), slice(slice), border(border) {}

void BorderImage::draw(const SDL2pp::Rect& dst) {
    const int src_w = image.GetWidth();
    const int src_h = image.GetHeight();

    const std::array<int, 3> src_x = {0, slice, src_w - slice};
    const std::array<int, 3> src_widths = {slice, src_w - 2 * slice, slice};
    const std::array<int, 3> src_y = {0, slice, src_h - slice};
    const std::array<int, 3> src_heights = {slice, src_h - 2 * slice, slice};

    const std::array<int, 3> dst_x = {dst.x, dst.x + border, dst.x + dst.w - border};
    const std::array<int, 3> dst_widths = {border, dst.w - 2 * border, border};
    const std::array<int, 3> dst_y = {dst.y, dst.y + border, dst.y + dst.h - border};
    const std::array<int, 3> dst_heights = {border, dst.h - 2 * border, border};

    for (size_t row = 0; row < 3; ++row) {
        for (size_t col = 0; col < 3; ++col) {
            renderer.Copy(image,
                          SDL2pp::Rect(src_x[col], src_y[row], src_widths[col], src_heights[row]),
                          SDL2pp::Rect(dst_x[col], dst_y[row], dst_widths[col], dst_heights[row]));
        }
    }
}
