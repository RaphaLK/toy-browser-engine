#pragma once

#include <cstdint>

namespace toy {

/// RGBA color with 8-bit unsigned channels.
struct Color {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    uint8_t a = 255;

    constexpr bool operator==(const Color&) const = default;
};

static_assert(sizeof(Color) == 4, "Color must be tightly packed 4-byte RGBA");

namespace colors {
inline constexpr Color transparent{0, 0, 0, 0};
inline constexpr Color black{0, 0, 0, 255};
inline constexpr Color white{255, 255, 255, 255};
inline constexpr Color red{255, 0, 0, 255};
inline constexpr Color green{0, 128, 0, 255};
inline constexpr Color blue{0, 0, 255, 255};
inline constexpr Color navy{0, 0, 128, 255};
}  // namespace colors

}  // namespace toy
