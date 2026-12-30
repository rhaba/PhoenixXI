/**
 * Farplane UI - the dock layouts: where the dock's panels go. The dock theme (docktheme.hpp) is how they look, and any
 * theme works in any layout. Headless: tools/test_docklayout.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_DOCKLAYOUT_HPP_INCLUDED
#define FARPLANEUI_DOCKLAYOUT_HPP_INCLUDED
#pragma once

#include "docktheme.hpp"

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string_view>

namespace farplaneui::ember
{
    // Where the dock's panels go ([layout] dockLayout). Ember: all in one dock. Modern: the party in its own frame at the
    // bottom right, which grows upward a row per member. Panels: no dock, each panel in its own frame, placed anywhere.
    enum class DockLayout : uint8_t { Ember, Modern, Panels };

    struct DockLayoutInfo
    {
        DockLayout layout;
        const char* name;  // ini value and /fpui dock argument, lower case. Saved settings use it: never rename one
        const char* label; // as the player reads it
    };
    inline constexpr DockLayoutInfo kDockLayoutInfo[] = {
        {DockLayout::Ember, "ember", "Ember"},
        {DockLayout::Modern, "modern", "Modern"},
        {DockLayout::Panels, "panels", "Panels"},
    };
    inline constexpr int kDockLayouts = static_cast<int>(std::size(kDockLayoutInfo));

    // The rows are in DockLayout's order, so a layout's value is its index.
    constexpr auto DockLayoutsInOrder(void) -> bool
    {
        for (int i = 0; i < kDockLayouts; ++i)
            if (static_cast<int>(kDockLayoutInfo[i].layout) != i)
                return false;
        return true;
    }
    static_assert(DockLayoutsInOrder());

    constexpr auto DockLayoutName(DockLayout layout) -> const char* { return kDockLayoutInfo[static_cast<size_t>(layout)].name; }

    constexpr auto DockLayoutLabel(DockLayout layout) -> const char* { return kDockLayoutInfo[static_cast<size_t>(layout)].label; }

    // False, leaving `out` alone, for a name that is no dock layout's.
    constexpr auto ParseDockLayout(std::string_view name, DockLayout& out) -> bool
    {
        for (const DockLayoutInfo& info : kDockLayoutInfo)
            if (SameThemeName(name, info.name))
            {
                out = info.layout;
                return true;
            }
        return false;
    }

    // The layout a theme came with up to 3.34, when the theme chose it. Never change a theme's: a player who updates
    // has no saved layout, and would find their screen rearranged.
    constexpr auto LayoutOfTheme(DockTheme theme) -> DockLayout
    {
        return theme == DockTheme::Modern || theme == DockTheme::Whitegate ? DockLayout::Modern : DockLayout::Ember;
    }
    // The saved layout, or the theme's where none (or an unknown one) is saved.
    constexpr auto SavedDockLayout(std::string_view saved, DockTheme theme) -> DockLayout
    {
        DockLayout layout = LayoutOfTheme(theme);
        ParseDockLayout(saved, layout);
        return layout;
    }

    // Whether the mask's accent line is drawn. It marks the top of the classic band; the dock and the panels have their
    // own frames, and where they leave a gap (left of Modern's party frame) the line crossed the scene.
    constexpr auto DrawsBandLine(bool wanted, bool dockOn) -> bool { return wanted && !dockOn; }
} // namespace farplaneui::ember

#endif // FARPLANEUI_DOCKLAYOUT_HPP_INCLUDED
