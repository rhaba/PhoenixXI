/**
 * Farplane UI - text that reads on a light panel. Colours the game gives (chat, how a monster cons) and colours with a
 * meaning are chosen for dark ground; a light dock theme deepens them until they read on its paper, keeping their hue.
 * Headless: tools/test_readable.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_READABLE_HPP_INCLUDED
#define FARPLANEUI_READABLE_HPP_INCLUDED
#pragma once

namespace farplaneui::readable
{
    // WCAG AA for text of ordinary size.
    inline constexpr float kContrast = 4.5f;

    // WCAG luminance, 0 to 1 a channel. The sRGB curve is its usual cubic fit, as pow is not constexpr.
    constexpr auto Linear(float v) -> float { return v * (v * (v * 0.305306f + 0.682171f) + 0.012523f); }
    constexpr auto Luminance(float r, float g, float b) -> float { return 0.2126f * Linear(r) + 0.7152f * Linear(g) + 0.0722f * Linear(b); }
    // Either way round: 1 for two alike, 21 for black and white.
    constexpr auto Contrast(float a, float b) -> float { return a > b ? (a + 0.05f) / (b + 0.05f) : (b + 0.05f) / (a + 0.05f); }

    // `c` darkened, no more than it needs, until it reads on ground of luminance `ground`. A colour that reads comes back as it is.
    template <typename Colour>
    constexpr auto Darken(const Colour& c, float ground) -> Colour
    {
        const auto at = [&](float k) {
            Colour out = c;
            out.r = c.r * k, out.g = c.g * k, out.b = c.b * k;
            return out;
        };
        const auto reads = [&](const Colour& x) {
            const float l = Luminance(x.r, x.g, x.b);
            return l < ground && Contrast(l, ground) >= kContrast;
        };
        if (reads(c))
            return c;
        float lo = 0.0f, hi = 1.0f; // black reads, c does not
        for (int i = 0; i < 8; ++i)
        {
            const float mid = (lo + hi) * 0.5f;
            (reads(at(mid)) ? lo : hi) = mid;
        }
        return at(lo);
    }
} // namespace farplaneui::readable

#endif // FARPLANEUI_READABLE_HPP_INCLUDED
