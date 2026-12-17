#include "paint/canvas.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

namespace toy::paint {

namespace {

int clamp_coord(float value, int max_bound) noexcept {
    if (std::isnan(value)) {
        return 0;
    }
    const float clamped = std::clamp(value, 0.0f, static_cast<float>(max_bound));
    return static_cast<int>(std::lround(clamped));
}

Color blend_over(Color src, Color dst) noexcept {
    if (src.a == 255) {
        return src;
    }
    if (src.a == 0) {
        return dst;
    }
    // Straight-alpha "source over" blend assuming an opaque destination canvas.
    const float alpha = static_cast<float>(src.a) / 255.0f;
    const float inv_alpha = 1.0f - alpha;
    const auto blend_channel = [alpha, inv_alpha](uint8_t s, uint8_t d) -> uint8_t {
        const float out = static_cast<float>(s) * alpha + static_cast<float>(d) * inv_alpha;
        return static_cast<uint8_t>(std::clamp(std::lround(out), 0l, 255l));
    };
    return Color{
        blend_channel(src.r, dst.r),
        blend_channel(src.g, dst.g),
        blend_channel(src.b, dst.b),
        255,
    };
}

}  // namespace

Canvas::Canvas(int width, int height, Color background)
    : width_(width), height_(height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Canvas width and height must be positive");
    }
    pixels_.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), background);
}

Color Canvas::pixel(int x, int y) const {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        throw std::out_of_range("Canvas::pixel coordinates out of bounds");
    }
    const std::size_t index = static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                              static_cast<std::size_t>(x);
    return pixels_[index];
}

void Canvas::clear(Color color) {
    std::fill(pixels_.begin(), pixels_.end(), color);
}

void Canvas::fill_rect(Rect rect, Color color) {
    if (rect.is_empty() || color.a == 0) {
        return;
    }

    const int x0 = clamp_coord(rect.left(), width_);
    const int y0 = clamp_coord(rect.top(), height_);
    const int x1 = clamp_coord(rect.right(), width_);
    const int y1 = clamp_coord(rect.bottom(), height_);

    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    for (int y = y0; y < y1; ++y) {
        const std::size_t row_offset = static_cast<std::size_t>(y) * static_cast<std::size_t>(width_);
        for (int x = x0; x < x1; ++x) {
            Color& dst = pixels_[row_offset + static_cast<std::size_t>(x)];
            dst = blend_over(color, dst);
        }
    }
}

bool Canvas::write_png(const std::filesystem::path& path, std::string* error_out) const {
    if (path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) {
            if (error_out) {
                *error_out = "Failed to create output directory: " + ec.message();
            }
            return false;
        }
    }

    const int stride = width_ * 4;
    const int ok = stbi_write_png(
        path.string().c_str(), width_, height_, 4, pixels_.data(), stride);
    if (ok == 0) {
        if (error_out) {
            *error_out = "Failed to write PNG file: " + path.string();
        }
        return false;
    }
    return true;
}

}  // namespace toy::paint
