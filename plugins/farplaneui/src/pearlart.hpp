#pragma once
// The linkshell's pearl beside a name: a ball in the linkshell's colour, in a gold setting (pure, tested headless by
// tools/test_pearlart.cpp). Drawn whole in its colour rather than tinted, so its light stays white and its gold gold.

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
        inline auto Over(Color top, Color under) -> Color
        {
            const float below = under.a * (1.0f - top.a), a = top.a + below;
            if (a <= 0.0f)
                return {};
            return {(top.r * top.a + under.r * below) / a, (top.g * top.a + under.g * below) / a, (top.b * top.a + under.b * below) / a, a};
        }
        inline auto Bump(float x, float y, float width) -> float { return std::exp(-(x * x + y * y) / width); }

        // The ball, x and y from -1 to 1 across it, y down. Lit from the top left.
        inline auto Ball(float x, float y, Color c) -> Color
        {
            const float r = std::sqrt(x * x + y * y), z = std::sqrt(std::max(0.0f, 1.0f - r * r));
            const float light = std::max(0.0f, -0.50f * x - 0.62f * y + 0.60f * z);
            const Color dark{c.r * 0.22f + 0.02f, c.g * 0.22f + 0.02f, c.b * 0.22f + 0.05f, 1.0f};
            const Color lit{c.r * 0.92f + 0.08f, c.g * 0.92f + 0.08f, c.b * 0.92f + 0.08f, 1.0f};
            Color out = Mix(dark, lit, Step(0.0f, 0.95f, light + 0.12f));
            // Light that comes out again on the far side.
            const Color through{Clamp(c.r * 0.75f + 0.35f), Clamp(c.g * 0.75f + 0.35f), Clamp(c.b * 0.75f + 0.35f), 1.0f};
            out = Mix(out, through, 0.55f * Bump(x - 0.30f, y - 0.42f, 0.13f) * (1.0f - Step(0.80f, 1.0f, r)));
            // Mother-of-pearl near the edge: rosy on one side, sea green on the other.
            const float side = r > 0.0f ? (x * 0.565f + y * 0.825f) / r : 0.0f; // the sine of the angle, turned a little
            const Color nacre = side > 0.0f ? Color{1.0f, 0.70f, 0.86f, 1.0f} : Color{0.66f, 1.0f, 0.90f, 1.0f};
            out = Mix(out, nacre, 0.22f * std::fabs(side) * Bump(r - 0.74f, 0.0f, 0.012f));
            // A soft sheen, and the lamp in it, lying along the edge.
            const float sx = x + 0.30f, sy = y + 0.36f, along = sx * 0.78f - sy * 0.62f, across = sx * 0.62f + sy * 0.78f;
            out = Mix(out, {1, 1, 1, 1}, 0.45f * Bump(sx, sy, 0.10f));
            return Mix(out, {1, 1, 1, 1}, 0.97f * (1.0f - Step(0.6f, 1.2f, along * along / 0.050f + across * across / 0.016f)));
        }
    } // namespace detail

    // The picture at x, y from -1 to 1 across its box, y down. `rgb`: 0xRRGGBB.
    [[nodiscard]] inline auto At(float x, float y, uint32_t rgb) -> Color
    {
        using namespace detail;
        constexpr float kOutline = 0.96f, kRing = 0.88f, kSeat = 0.79f, kBall = 0.75f, kSoft = 0.03f; // radii
        const float r    = std::sqrt(x * x + y * y);
        const auto within = [r](float radius) { return 1.0f - Step(radius - kSoft, radius + kSoft, r); };
        const Color shell{static_cast<float>((rgb >> 16) & 0xFF) / 255.0f, static_cast<float>((rgb >> 8) & 0xFF) / 255.0f, static_cast<float>(rgb & 0xFF) / 255.0f, 1.0f};
        const float shine = r > 0.0f ? 0.55f - 0.45f * (x * 0.628f + y * 0.778f) / r : 0.55f; // the gold is brightest at the top left
        Color out{0.0f, 0.0f, 0.0f, 0.85f * within(kOutline)};
        out        = Over({0.55f + 0.45f * shine, 0.40f + 0.44f * shine, 0.18f + 0.42f * shine, within(kRing)}, out);
        out        = Over({0.05f, 0.03f, 0.05f, within(kSeat)}, out);
        Color ball = Ball(x / kBall, y / kBall, shell);
        ball.a     = within(kBall);
        return Over(ball, out);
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
