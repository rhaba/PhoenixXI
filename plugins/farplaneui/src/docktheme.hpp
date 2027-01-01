/**
 * Farplane UI - the dock themes: one row each, for everything that only needs a theme's name or folder.
 * Colours are ember.cpp's kPresets. Headless: tools/test_docktheme.cpp includes this without Ashita.
 *
 * To add a theme: a DockTheme value, its row here in the same order, and its palette in kPresets.
 */
#ifndef FARPLANEUI_DOCKTHEME_HPP_INCLUDED
#define FARPLANEUI_DOCKTHEME_HPP_INCLUDED
#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string_view>

namespace farplaneui::ember
{
    // The dock's look ([layout] dockTheme). Players read Ember as Brass and Modern as Crystal: up to 3.34 those names meant a
    // look and a layout, and now they name the layouts (docklayout.hpp).
    enum class DockTheme : uint8_t { Ember, Modern, Metalworks, Whitegate, Winter, FlowerField, MoonlitLake };

    struct DockThemeInfo
    {
        DockTheme theme;
        const char* name;   // ini value, lower case. Saved settings use it: never rename one
        const char* label;  // as the player reads it, and /fpui theme's argument
        const char* folder; // the theme's art, looked in before ember_dock\; "" for Ember (no redirect)
        const char* barFill; // the Timers' and cast bar's framed bar: bars\fill_<barFill>[_white].png (modules/bars.cpp)
    };
    inline constexpr DockThemeInfo kDockThemeInfo[] = {
        {DockTheme::Ember, "ember", "Brass", "", "ember"},
        {DockTheme::Modern, "modern", "Crystal", "modern_dock\\", "misty"},
        {DockTheme::Metalworks, "metalworks", "Metalworks", "metalworks_dock\\", "hatch"},
        {DockTheme::Whitegate, "whitegate", "Whitegate", "whitegate_dock\\", "gilded"},
        {DockTheme::Winter, "winter", "Phoenix Winter", "winter_dock\\", "misty"},
        {DockTheme::FlowerField, "flowerfield", "Flower field", "flowerfield_dock\\", "gilded"},
        {DockTheme::MoonlitLake, "moonlitlake", "Moonlit lake", "moonlitlake_dock\\", "misty"},
    };
    inline constexpr int kDockThemes = static_cast<int>(std::size(kDockThemeInfo));

    // The rows are in DockTheme's order, so a theme's value is its index.
    constexpr auto DockThemesInOrder(void) -> bool
    {
        for (int i = 0; i < kDockThemes; ++i)
            if (static_cast<int>(kDockThemeInfo[i].theme) != i)
                return false;
        return true;
    }
    static_assert(DockThemesInOrder());

    constexpr auto DockThemeName(DockTheme theme) -> const char* { return kDockThemeInfo[static_cast<size_t>(theme)].name; }
    constexpr auto DockThemeLabel(DockTheme theme) -> const char* { return kDockThemeInfo[static_cast<size_t>(theme)].label; }
    constexpr auto DockThemeFolder(DockTheme theme) -> const char* { return kDockThemeInfo[static_cast<size_t>(theme)].folder; }
    constexpr auto DockThemeBarFill(DockTheme theme) -> const char* { return kDockThemeInfo[static_cast<size_t>(theme)].barFill; }
    // The fills the bar art has (resources\farplaneui\bars\); hatch and stone tile, and hatch scrolls.
    inline constexpr const char* kBarFills[] = {"ember", "twilight", "gilded", "misty", "hatch", "stone"};
    constexpr auto IsBarFill(std::string_view fill) -> bool
    {
        for (const char* f : kBarFills)
            if (fill == f)
                return true;
        return false;
    }

    // Theme names compare without case (ASCII).
    constexpr auto SameThemeName(std::string_view a, std::string_view b) -> bool
    {
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
        if (a.size() != b.size())
            return false;
        for (size_t i = 0; i < a.size(); ++i)
            if (lower(a[i]) != lower(b[i]))
                return false;
        return true;
    }
    // Takes a theme's ini name or its label. False, leaving `out` alone, for a name that is no dock theme's.
    constexpr auto ParseDockTheme(std::string_view name, DockTheme& out) -> bool
    {
        for (const DockThemeInfo& info : kDockThemeInfo)
            if (SameThemeName(name, info.name) || SameThemeName(name, info.label))
            {
                out = info.theme;
                return true;
            }
        return false;
    }
} // namespace farplaneui::ember

#endif // FARPLANEUI_DOCKTHEME_HPP_INCLUDED
