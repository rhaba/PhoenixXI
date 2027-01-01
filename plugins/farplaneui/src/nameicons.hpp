// FarplaneUI - the icons the game puts around a name, and our own badges for them (pure, tested headless by tools/test_nameicons.cpp).
//
// The game writes a name with its icons as single bytes of 0x80 and up around the letters: the linkshell's pearl, away,
// looking for a party and so on. Split() takes the letters and the icons apart; Of() says what FarplaneUI draws for each.
// What each byte looks like was seen in the game (all of 0x8E to 0xB1, drawn by its own name routine), and when it is
// used was read in our own disassembly of the routine that writes the names (FFXiMain RVA 0x97500). Its place in the game's
// picture is from the table beside that picture in ROM\0\1.DAT, which has one for each byte from 0x8F to 0xAD.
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
        Pearl, // the linkshell's, in its own colour: the game's picture (gameicons.hpp), or pearlart.hpp's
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
        int sheet;         // its place in the game's own picture (gameicons.hpp), which is what is drawn; ours if that can't be read
    };

    inline constexpr uint8_t kPearl = 0x92; // the linkshell's
    inline constexpr Icon kIcons[] = {
        {0x8E, Shape::Disc, 0x4a4fc4, "P", "PlayOnline", 0},
        {0x8F, Shape::Disc, 0xd8402c, "\x96", "disconnected", 1},
        {0x90, Shape::Disc, 0x5b8fbd, "\x85", "away", 2},
        {0x91, Shape::Disc, 0x3f9a4c, "!", "looking for a party", 3},
        {kPearl, Shape::Pearl, 0, "", "linkshell, in its colour", 8},
        {0x93, Shape::Leaf, 0xd9d23a, "", "new adventurer", 25},
        {0x94, Shape::Shield, 0x8d8f96, "", "in a duel or match", 7},
        {0x95, Shape::Disc, 0x4a4fc4, "P", "PlayOnline", 0},
        {0x96, Shape::Square, 0xc23a30, "GM", "Game Master", 17},
        {0x97, Shape::Square, 0xc23a30, "GM", "Game Master", 17},
        {0x98, Shape::Square, 0xc23a30, "GM", "Game Master", 17},
        {0x99, Shape::Disc, 0xd8605c, "", "red triangle", 26},
        {0x9A, Shape::Disc, 0x7a5638, "", "treasure chest", 24},
        {0x9B, Shape::Disc, 0xc99a74, "", "open hands", 10},
        {0x9C, Shape::Bag, 0xb98a4e, "", "bazaar", 11},
        {0x9D, Shape::Disc, 0xc8443a, "!", "party looking for members", 27},
        {0x9E, Shape::Square, 0xc23a30, "S", "San d'Oria", 4},
        {0x9F, Shape::Square, 0x3f62c0, "B", "Bastok", 5},
        {0xA0, Shape::Square, 0x5c9a3a, "W", "Windurst", 6},
        {0xA1, Shape::Disc, 0xd8402c, "?", "wants help", 9},
        {0xA2, Shape::Disc, 0x3f8fae, "M", "mentor", 21},
        {0xA3, Shape::Shield, 0x3f72b8, "", "blue team", 13},
        {0xA4, Shape::Shield, 0x5c9a3a, "", "green team", 12},
        {0xA5, Shape::Disc, 0x9a5a34, "", "carries the stone", 14},
        {0xA6, Shape::Square, 0xb3202c, "", "red team", 30},
        {0xA7, Shape::Square, 0x2c34b0, "", "blue team", 31},
        {0xA8, Shape::Disc, 0xc79a34, "Lv", "level sync", 22},
        {0xA9, Shape::Shield, 0x8d8f96, "", "sword and shield", 18},
        {0xAA, Shape::Star, 0xe8b93a, "", "star", 15},
        {0xAB, Shape::Disc, 0x7f7ac4, "Mo", "monstrosity", 19},
        {0xAC, Shape::Disc, 0x3f9a4c, "!", "looking for a party, with a star", 3},
        {0xAD, Shape::Star, 0xe8b93a, "", "star", 15},
        {0xAE, Shape::Square, 0xc23a30, "GM", "Game Master", 17},
        {0xAF, Shape::Square, 0xc23a30, "GM", "Game Master", 17},
        {0xB0, Shape::Square, 0xc23a30, "GM", "Game Master", 17},
        {0xB1, Shape::Disc, 0x3f8fae, "M", "mentor", 21},
    };
    // nullptr for a byte that is no icon.
    [[nodiscard]] constexpr auto Of(uint8_t code) -> const Icon*
    {
        for (const Icon& i : kIcons)
            if (i.code == code)
                return &i;
        return nullptr;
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
