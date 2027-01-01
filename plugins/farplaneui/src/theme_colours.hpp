/**
 * Farplane UI - each dock theme's version of the colours written straight into the code for Ember.
 * A theme without a table here draws them as written. ember::Themed (ember.hpp) asks for the current theme.
 * Headless: tools/test_docktheme.cpp includes this without Ashita.
 *
 * A colour that isn't listed has a meaning (a warning, a spell's skill, a loot state) and comes back as it is.
 */
#ifndef FARPLANEUI_THEME_COLOURS_HPP_INCLUDED
#define FARPLANEUI_THEME_COLOURS_HPP_INCLUDED
#pragma once

#include "docktheme.hpp"

#include <cstdint>
#include <span>

namespace farplaneui::ember
{
    // Ember's colour and the theme's, 0xRRGGBB.
    struct ColourPair
    {
        uint32_t from, to;
    };
    inline constexpr ColourPair kMetalworksColours[] = {
        // Navy glass -> steel, dark to light
        {0x0a0c18, 0x141617}, {0x0e1020, 0x1b1e1f}, {0x101322, 0x1b1e1f}, {0x101324, 0x1b1e1f}, {0x141729, 0x33383a}, {0x161a30, 0x2c3032},
        {0x1a1f38, 0x33383a}, {0x1e2238, 0x43494b}, {0x1e233c, 0x43494b}, {0x20263f, 0x2c3032}, {0x2a2f4a, 0x43494b},
        // Brass -> bare steel
        {0xe6b479, 0xc3c9ca}, {0xe8c27a, 0xc3c9ca}, {0xd2a46c, 0xbcc1bf}, {0xfff0dc, 0xc3c9ca}, {0xfff3e0, 0xf0eee6},
        // The ember accent -> oxide red; as text, its light tint
        {0xcf733e, 0xa8402b}, {0xd9773a, 0xa8402b}, {0xe08a4a, 0xbf4c34}, {0xa9471b, 0x7c2c1c}, {0xffb067, 0xf0a08a},
        // Text: ivory and its warm greys -> enamel and steel greys
        {0xf3e9d8, 0xf0eee6}, {0xdcd2c2, 0xd9dad5}, {0xd9cdb8, 0xbcc1bf}, {0x9a8f80, 0xacb2b3},
        // Dark ink on the bright ember fill -> enamel on the darker oxide
        {0x1a1020, 0xf0eee6}, {0x1b0f08, 0xf0eee6},
    };
    inline constexpr ColourPair kWhitegateColours[] = {
        // Navy glass -> aubergine lacquer, dark to light
        {0x0a0c18, 0x14091a}, {0x0e1020, 0x180b1f}, {0x101322, 0x180b1f}, {0x101324, 0x180b1f}, {0x141729, 0x2a1633}, {0x161a30, 0x241230},
        {0x1a1f38, 0x311b3b}, {0x1e2238, 0x3d2549}, {0x1e233c, 0x3d2549}, {0x20263f, 0x241230}, {0x2a2f4a, 0x3d2549},
        // Brass: lines -> turquoise, titles -> gold
        {0xe6b479, 0x2bb3a7}, {0xe8c27a, 0xffcf6b}, {0xd2a46c, 0xcbb8cc}, {0xfff0dc, 0xf3e8d2}, {0xfff3e0, 0xf8f0e0},
        // The ember accent -> saffron
        {0xcf733e, 0xe9a52b}, {0xd9773a, 0xe9a52b}, {0xe08a4a, 0xf5b94a}, {0xa9471b, 0xb97f1e}, {0xffb067, 0xffcf6b},
        // Text: ivory and its warm greys -> cream and mauve greys
        {0xf3e9d8, 0xf8f0e0}, {0xdcd2c2, 0xe3d5df}, {0xd9cdb8, 0xcbb8cc}, {0x9a8f80, 0xa793ab},
        // Dark ink on the bright accent fill
        {0x1a1020, 0x2a1633}, {0x1b0f08, 0x2a1633},
    };
    inline constexpr ColourPair kWinterColours[] = {
        // Navy glass -> night blue, dark to light
        {0x0a0c18, 0x08111a}, {0x0e1020, 0x0b1520}, {0x101322, 0x0b1520}, {0x101324, 0x0b1520}, {0x141729, 0x13212f}, {0x161a30, 0x101c29},
        {0x1a1f38, 0x1a2c3e}, {0x1e2238, 0x22384d}, {0x1e233c, 0x22384d}, {0x20263f, 0x101c29}, {0x2a2f4a, 0x22384d},
        // Brass: lines -> ice, titles -> frost
        {0xe6b479, 0x5cbde9}, {0xe8c27a, 0xd4e2ec}, {0xd2a46c, 0xa3bccf}, {0xfff0dc, 0xd4e2ec}, {0xfff3e0, 0xeef6fb},
        // The ember accent -> ice blue
        {0xcf733e, 0x5cbde9}, {0xd9773a, 0x5cbde9}, {0xe08a4a, 0x7bcbef}, {0xa9471b, 0x2f8cbf}, {0xffb067, 0xa9e1f8},
        // Text: ivory and its warm greys -> frost and blue greys
        {0xf3e9d8, 0xeef6fb}, {0xdcd2c2, 0xd4e2ec}, {0xd9cdb8, 0xa3bccf}, {0x9a8f80, 0x8fa7ba},
        // Dark ink on the bright accent fill
        {0x1a1020, 0x0b1520}, {0x1b0f08, 0x0b1520},
    };
    inline constexpr ColourPair kFlowerFieldColours[] = {
        // Navy glass -> the night's blue, dark to light
        {0x0a0c18, 0x060a16}, {0x0e1020, 0x0b1020}, {0x101322, 0x0b1020}, {0x101324, 0x0b1020}, {0x141729, 0x121a33}, {0x161a30, 0x0f1629},
        {0x1a1f38, 0x18213f}, {0x1e2238, 0x1d2747}, {0x1e233c, 0x1d2747}, {0x20263f, 0x0f1629}, {0x2a2f4a, 0x1d2747},
        // Brass -> gold
        {0xe6b479, 0xffc56b}, {0xe8c27a, 0xffc56b}, {0xd2a46c, 0xc9b08c}, {0xfff0dc, 0xffe0ac}, {0xfff3e0, 0xf6ead2},
        // The ember accent -> the flowers' orange
        {0xcf733e, 0xffa040}, {0xd9773a, 0xffa040}, {0xe08a4a, 0xffb862}, {0xa9471b, 0xc46a1c}, {0xffb067, 0xffc98a},
        // Text: ivory and its warm greys -> the site's ivory and violet greys
        {0xf3e9d8, 0xf6ead2}, {0xdcd2c2, 0xe9e1d2}, {0xd9cdb8, 0xc6bdc6}, {0x9a8f80, 0xa39cae},
        // Dark ink on the bright accent fill
        {0x1a1020, 0x1a0d04}, {0x1b0f08, 0x1a0d04},
    };
    inline constexpr ColourPair kMoonlitLakeColours[] = {
        // Navy glass -> the night's blue, dark to light
        {0x0a0c18, 0x060a16}, {0x0e1020, 0x0b1020}, {0x101322, 0x0b1020}, {0x101324, 0x0b1020}, {0x141729, 0x121a33}, {0x161a30, 0x0f1629},
        {0x1a1f38, 0x18213f}, {0x1e2238, 0x1d2747}, {0x1e233c, 0x1d2747}, {0x20263f, 0x0f1629}, {0x2a2f4a, 0x1d2747},
        // Brass: lines -> the lake's teal, titles -> gold
        {0xe6b479, 0x7fd6d0}, {0xe8c27a, 0xffc56b}, {0xd2a46c, 0xa9c4c6}, {0xfff0dc, 0xc9f3ef}, {0xfff3e0, 0xf6ead2},
        // The ember accent -> teal
        {0xcf733e, 0x7fd6d0}, {0xd9773a, 0x7fd6d0}, {0xe08a4a, 0xa2e6e1}, {0xa9471b, 0x3f8f8b}, {0xffb067, 0xb4ebe6},
        // Text: ivory and its warm greys -> the site's ivory and violet greys
        {0xf3e9d8, 0xf6ead2}, {0xdcd2c2, 0xe9e1d2}, {0xd9cdb8, 0xc6bdc6}, {0x9a8f80, 0xa39cae},
        // Dark ink on the bright accent fill
        {0x1a1020, 0x06201f}, {0x1b0f08, 0x06201f},
    };
    constexpr auto ThemeColours(DockTheme theme) -> std::span<const ColourPair>
    {
        switch (theme)
        {
        case DockTheme::Metalworks: return kMetalworksColours;
        case DockTheme::Whitegate: return kWhitegateColours;
        case DockTheme::Winter: return kWinterColours;
        case DockTheme::FlowerField: return kFlowerFieldColours;
        case DockTheme::MoonlitLake: return kMoonlitLakeColours;
        default: return {};
        }
    }

    // 0xRRGGBBAA in and out; the alpha is kept.
    constexpr auto ThemeColour(DockTheme theme, uint32_t rgba) -> uint32_t
    {
        for (const ColourPair& p : ThemeColours(theme))
            if (p.from == rgba >> 8)
                return (p.to << 8) | (rgba & 0xFF);
        return rgba;
    }
} // namespace farplaneui::ember

#endif // FARPLANEUI_THEME_COLOURS_HPP_INCLUDED
