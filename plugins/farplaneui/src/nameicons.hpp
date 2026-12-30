// FarplaneUI - the icons the game puts around a name, as our own badges (pure, tested headless by tools/test_nameicons.cpp).
//
// The game writes a name with its icons as single bytes of 0x80 and up around the letters: the linkshell's pearl, away,
// looking for a party and so on. Split() takes the letters and the icons apart; Of() says what FarplaneUI draws for each.
// What each byte looks like was seen in the game (all of 0x8E to 0xB1, drawn by its own name routine), and when it is
// used was read in our own disassembly of the routine that writes the names (FFXiMain RVA 0x97500).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace farplaneui::nameicons
{
    enum class Shape : uint8_t
    {
        Disc,
        Square,
        Shield,
        Pearl, // the linkshell's, drawn by pearlart.hpp in its own colour
        Leaf,  // two leaves in a V: a new adventurer
        Star,
        Bag,
    };
    inline constexpr size_t kShapes = 7;

    struct Icon
    {
        uint8_t code;
        Shape shape;
        uint32_t rgb;      // 0: the colour the game gives with the name (the linkshell's)
        const char* glyph; // on it, in cp1252; "" for none
        const char* means; // for the settings page
    };

    inline constexpr Icon kIcons[] = {
        {0x8E, Shape::Disc, 0x4a4fc4, "P", "PlayOnline"},
        {0x8F, Shape::Disc, 0xd8402c, "\x96", "disconnected"},
        {0x90, Shape::Disc, 0x5b8fbd, "\x85", "away"},
        {0x91, Shape::Disc, 0x3f9a4c, "!", "looking for a party"},
        {0x92, Shape::Pearl, 0, "", "linkshell, in its colour"},
        {0x93, Shape::Leaf, 0xd9d23a, "", "new adventurer"},
        {0x94, Shape::Shield, 0x8d8f96, "", "in a duel or match"},
        {0x95, Shape::Disc, 0x4a4fc4, "P", "PlayOnline"},
        {0x96, Shape::Square, 0xc23a30, "GM", "Game Master"},
        {0x97, Shape::Square, 0xc23a30, "GM", "Game Master"},
        {0x98, Shape::Square, 0xc23a30, "GM", "Game Master"},
        {0x99, Shape::Square, 0xc23a30, "GM", "Game Master"},
        {0x9C, Shape::Bag, 0xb98a4e, "", "bazaar"},
        {0x9D, Shape::Disc, 0xc8443a, "!", "party looking for members"},
        {0x9E, Shape::Square, 0xc23a30, "S", "San d'Oria"},
        {0x9F, Shape::Square, 0x3f62c0, "B", "Bastok"},
        {0xA0, Shape::Square, 0x5c9a3a, "W", "Windurst"},
        {0xA1, Shape::Disc, 0xd8402c, "?", "wants help"},
        {0xA2, Shape::Disc, 0x3f8fae, "M", "mentor"},
        {0xA3, Shape::Shield, 0x3f72b8, "", "blue team"},
        {0xA4, Shape::Shield, 0x5c9a3a, "", "green team"},
        {0xA5, Shape::Disc, 0x9a5a34, "", "carries the stone"},
        {0xA6, Shape::Square, 0xb3202c, "", "red team"},
        {0xA7, Shape::Square, 0x2c34b0, "", "blue team"},
        {0xA8, Shape::Disc, 0xc79a34, "Lv", "level sync"},
        {0xAA, Shape::Star, 0xe8b93a, "", "star"},
        {0xAB, Shape::Disc, 0x7f7ac4, "Mo", "monstrosity"},
        {0xAE, Shape::Square, 0xc23a30, "GM", "Game Master"},
        {0xAF, Shape::Square, 0xc23a30, "GM", "Game Master"},
        {0xB0, Shape::Square, 0xc23a30, "GM", "Game Master"},
        {0xB1, Shape::Disc, 0x3f8fae, "M", "mentor"},
    };
    // For one of the game's icons the table has no meaning for: something is shown, so it isn't lost.
    inline constexpr Icon kUnknown{0, Shape::Disc, 0x8a8f9c, "", "another of the game's icons"};
    inline constexpr uint8_t kFirst = 0x8E, kLast = 0xB1; // the game's name icons

    // nullptr for a byte that is no icon.
    [[nodiscard]] constexpr auto Of(uint8_t code) -> const Icon*
    {
        for (const Icon& i : kIcons)
            if (i.code == code)
                return &i;
        return code >= kFirst && code <= kLast ? &kUnknown : nullptr;
    }

    // The linkshell's colour as the game keeps it: 0x00BBGGRR, no opacity. As 0xRRGGBB.
    [[nodiscard]] constexpr auto ShellRgb(uint32_t game) -> uint32_t
    {
        return ((game & 0xFF) << 16) | (game & 0xFF00) | ((game >> 16) & 0xFF);
    }

    struct Name
    {
        char text[37]{}; // the letters alone; empty when the game's name is only blanks
        std::array<const Icon*, 6> icons{};
        size_t count{0};
    };
    // A name as the game writes it, taken apart. Reads at most 36 bytes, as the game does.
    [[nodiscard]] constexpr auto Split(const char* raw) -> Name
    {
        Name out;
        size_t n = 0;
        for (size_t i = 0; i < sizeof out.text - 1 && raw[i] != '\0'; ++i)
        {
            const auto c = static_cast<uint8_t>(raw[i]);
            if (c >= 0x80)
            {
                const Icon* icon = Of(c);
                if (icon != nullptr && out.count < out.icons.size())
                    out.icons[out.count++] = icon;
            }
            else if (c > ' ' || (c == ' ' && n > 0)) // no control bytes, nothing blank in front
                out.text[n++] = raw[i];
        }
        while (n > 0 && out.text[n - 1] == ' ')
            out.text[--n] = '\0';
        return out;
    }

    // Whether the shape covers a point, x and y from -1 to 1, y down.
    [[nodiscard]] constexpr auto Covers(Shape s, float x, float y) -> bool
    {
        const float r2 = x * x + y * y, ax = x < 0 ? -x : x;
        switch (s)
        {
        case Shape::Disc: return r2 <= 0.81f;
        case Shape::Pearl: return r2 <= 0.72f;
        case Shape::Square: return ax <= 0.85f && y >= -0.85f && y <= 0.85f;
        case Shape::Shield: return y >= -0.85f && y <= 0.9f && ax <= (y < 0.0f ? 0.75f : 0.75f * (1.0f - y * y / 0.82f));
        case Shape::Leaf: return ax >= 0.08f && ax <= 0.72f && y >= -0.9f + 0.55f * (0.72f - ax) && y <= 0.85f - 0.75f * ax;
        case Shape::Star:
        {
            // Five points: inside at least four of the five edges' half-planes.
            constexpr float nx[5] = {0.0f, 0.9511f, 0.5878f, -0.5878f, -0.9511f}, ny[5] = {1.0f, 0.3090f, -0.8090f, -0.8090f, 0.3090f};
            int in = 0;
            for (int k = 0; k < 5; ++k)
                in += x * nx[k] + (y - 0.05f) * ny[k] <= 0.29f ? 1 : 0;
            return in >= 4 && r2 <= 1.0f;
        }
        case Shape::Bag:
        {
            const float by = (y - 0.28f) / 0.62f, bx = x / 0.75f;
            const bool neck = y >= -0.9f && y <= -0.3f && ax <= 0.18f + 0.5f * (y < -0.55f ? -0.55f - y : 0.0f);
            return bx * bx + by * by <= 1.0f || neck;
        }
        }
        return false;
    }
} // namespace farplaneui::nameicons
