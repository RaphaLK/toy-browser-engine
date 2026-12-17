#pragma once

#include "core/color.hpp"
#include "core/geometry.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace toy::paint {

/// 2D RGBA pixel buffer representing the rendered viewport.
class Canvas {
public:
    Canvas(int width, int height, Color background = colors::white);

    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }

    /// Returns the pixel at (x, y). Throws std::out_of_range if off-canvas.
    Color pixel(int x, int y) const;

    /// Direct read-only access to row-major RGBA pixel data.
    const std::vector<Color>& pixels() const noexcept { return pixels_; }

    /// Fills the entire canvas with a single color.
    void clear(Color color);

    /// Fills an axis-aligned rectangle, clipping safely to the canvas bounds.
    void fill_rect(Rect rect, Color color);

    /// Writes the canvas contents to a PNG file. Returns false on I/O failure.
    bool write_png(const std::filesystem::path& path, std::string* error_out = nullptr) const;

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<Color> pixels_;
};

}  // namespace toy::paint
