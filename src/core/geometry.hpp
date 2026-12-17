#pragma once

namespace toy {

/// 2D point in CSS/layout pixel coordinates.
struct Point {
    float x = 0.0f;
    float y = 0.0f;

    constexpr bool operator==(const Point&) const = default;
};

/// 2D extent in CSS/layout pixel coordinates.
struct Size {
    float width = 0.0f;
    float height = 0.0f;

    constexpr bool operator==(const Size&) const = default;
};

/// Box edge thicknesses (used for margin, border, and padding).
struct EdgeSizes {
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
    float left = 0.0f;

    constexpr bool operator==(const EdgeSizes&) const = default;
};

/// Axis-aligned rectangle in CSS/layout pixel coordinates.
struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    constexpr bool operator==(const Rect&) const = default;

    constexpr float left() const noexcept { return x; }
    constexpr float top() const noexcept { return y; }
    constexpr float right() const noexcept { return x + width; }
    constexpr float bottom() const noexcept { return y + height; }
    constexpr bool is_empty() const noexcept { return width <= 0.0f || height <= 0.0f; }
};

}  // namespace toy
