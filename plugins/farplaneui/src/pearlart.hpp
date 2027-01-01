#pragma once
// The linkshell's pearl beside a name, for when the game's own can't be read (gameicons.hpp): a ball in the linkshell's
// colour with a notch in its right side, the shape the game's has (pure, tested headless by tools/test_pearlart.cpp).
// Drawn whole in its colour rather than tinted, so its light stays white.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace farplaneui::pearlart
{
    struct Color
    {
        float r{0}, g{0}, b{0}, a{0}; // straight alpha
    };

    namespace detail
    {
        inline auto Clamp(float v) -> float { return std::clamp(v, 0.0f, 1.0f); }
        inline auto Step(float from, float to, float v) -> float
        {
            const float t = Clamp((v - from) / (to - from));
            return t * t * (3.0f - 2.0f * t);
        }
        inline auto Mix(Color a, Color b, float t) -> Color { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a}; }
        inline auto Bump(float x, float y, float width) -> float { return std::exp(-(x * x + y * y) / width); }

    } // namespace detail

    // The picture at x, y from -1 to 1 across its box, y down, lit from the top left. `rgb`: 0xRRGGBB.
    [[nodiscard]] inline auto At(float x, float y, uint32_t rgb) -> Color
    {
        using namespace detail;
        constexpr float kBall = 0.90f, kNotchX = 0.86f, kNotchY = -0.40f, kNotch = 0.36f, kSoft = 0.04f; // radii, and the notch's middle
        const float r = std::sqrt(x * x + y * y), n = std::hypot(x - kNotchX, y - kNotchY);
        const Color c{static_cast<float>((rgb >> 16) & 0xFF) / 255.0f, static_cast<float>((rgb >> 8) & 0xFF) / 255.0f, static_cast<float>(rgb & 0xFF) / 255.0f, 1.0f};
        const float bx = x / kBall, by = y / kBall, z = std::sqrt(std::max(0.0f, 1.0f - bx * bx - by * by));
        const Color dark{c.r * 0.40f, c.g * 0.40f, c.b * 0.40f, 1.0f};
        const Color lit{c.r * 0.85f + 0.15f, c.g * 0.85f + 0.15f, c.b * 0.85f + 0.15f, 1.0f};
        Color out = Mix(dark, lit, Step(-0.35f, 0.95f, -0.50f * bx - 0.45f * by + 0.55f * z));
        // The notch's lip is in shadow, and the far side of it catches a little light.
        out = Mix(out, dark, 0.65f * (1.0f - Step(kNotch, kNotch + 0.16f, n)));
        out = Mix(out, lit, 0.35f * Bump(x - 0.52f, y - 0.26f, 0.05f));
        out = Mix(out, {1, 1, 1, 1}, 0.75f * Bump(x + 0.32f, y + 0.40f, 0.045f)); // the lamp in it
        out.a = (1.0f - Step(kBall - kSoft, kBall + kSoft, r)) * Step(kNotch - kSoft, kNotch + kSoft, n);
        return out;
    }

    // One pixel of a picture `size` pixels wide, from kSub x kSub points in it.
    [[nodiscard]] inline auto Pixel(int px, int py, int size, uint32_t rgb) -> Color
    {
        constexpr int kSub = 3;
        Color sum;
        for (int s = 0; s < kSub * kSub; ++s)
        {
            const auto place = [size](int p, int sub) { return (static_cast<float>(p) + (static_cast<float>(sub) + 0.5f) / kSub) / static_cast<float>(size) * 2.0f - 1.0f; };
            const Color c    = At(place(px, s % kSub), place(py, s / kSub), rgb);
            sum = {sum.r + c.r * c.a, sum.g + c.g * c.a, sum.b + c.b * c.a, sum.a + c.a};
        }
        if (sum.a <= 0.0f)
            return {};
        return {sum.r / sum.a, sum.g / sum.a, sum.b / sum.a, sum.a / (kSub * kSub)};
    }
} // namespace farplaneui::pearlart
