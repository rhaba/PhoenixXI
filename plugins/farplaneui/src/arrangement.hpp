/**
 * Farplane UI - the Panels layout's starting arrangements: Dock, Corners and Party left (the layout prototype's). Each
 * moves the five dock panels from where the dock would put them. Headless: tools/test_arrangement.cpp includes this.
 */
#ifndef FARPLANEUI_ARRANGEMENT_HPP_INCLUDED
#define FARPLANEUI_ARRANGEMENT_HPP_INCLUDED
#pragma once

#include "docktheme.hpp"

#include <array>
#include <cstdint>
#include <iterator>
#include <string_view>

namespace farplaneui::ember::arrange
{
    enum class Arrangement : uint8_t { Dock, Corners, PartyLeft };

    struct Info
    {
        Arrangement arrangement;
        const char* name;  // /fpui dock panels argument, lower case
        const char* label; // as the player reads it
    };
    inline constexpr Info kArrangements[] = {
        {Arrangement::Dock, "dock", "Dock"},
        {Arrangement::Corners, "corners", "Corners"},
        {Arrangement::PartyLeft, "left", "Party left"},
    };
    inline constexpr int kCount = static_cast<int>(std::size(kArrangements));

    constexpr auto Label(Arrangement a) -> const char* { return kArrangements[static_cast<size_t>(a)].label; }

    // False, leaving `out` alone, for a name that is no arrangement's.
    constexpr auto Parse(std::string_view name, Arrangement& out) -> bool
    {
        for (const Info& info : kArrangements)
            if (SameThemeName(name, info.name))
            {
                out = info.arrangement;
                return true;
            }
        return false;
    }

    // The five dock panels, as the layout has them: party is its rows, the status icons on their left.
    template <typename Rect>
    struct Panels
    {
        Rect chat, map, dps, party, gear;
    };

    // In screen px. inset: a frame's border; rise: its room above that for the theme's tiles; gap: between two frames;
    // laneW: the status icons and their gap, left of the party; margin: from the screen's edges; edge and top: the map's
    // room from the right edge and from the top in Corners. edge clears the game's own menu column (Commands, Help,
    // Network) and the side rail's tabs: kMenuClear at 1080p.
    // The game's menu column is about 125 px wide at 1080p (measured at 1440p, 2026-12-21); this leaves a gap past it.
    inline constexpr float kMenuClear = 170.0f;
    struct Room
    {
        float screenW, screenH, inset, rise, gap, laneW, margin, edge, top;
    };

    // Each panel's frame, as BuildDock draws it (ember::PanelFrames): chat, map, DPS, party with its icons, equipment.
    template <typename Rect>
    auto Frames(const Panels<Rect>& p, const Room& m) -> std::array<Rect, 5>
    {
        const auto frame = [&](const Rect& r, float left) {
            return Rect{r.x - left - m.inset, r.y - m.inset - m.rise, r.w + left + 2 * m.inset, r.h + 2 * m.inset + m.rise};
        };
        return {frame(p.chat, 0), frame(p.map, 0), frame(p.dps, 0), frame(p.party, m.laneW), frame(p.gear, 0)};
    }

    // Every frame on the screen and none over another.
    template <typename Rect>
    auto Fits(const std::array<Rect, 5>& frames, float screenW, float screenH) -> bool
    {
        for (size_t i = 0; i < frames.size(); ++i)
        {
            const Rect& a = frames[i];
            if (a.x < 0.0f || a.y < 0.0f || a.x + a.w > screenW + 0.5f || a.y + a.h > screenH + 0.5f)
                return false;
            for (size_t j = i + 1; j < frames.size(); ++j)
            {
                const Rect& b = frames[j];
                if (a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h)
                    return false;
            }
        }
        return true;
    }

    // The panels moved to `a`, from where the dock would have them (`stock`). Sizes don't change.
    template <typename Rect>
    auto Arrange(Arrangement a, const Panels<Rect>& stock, const Room& m) -> Panels<Rect>
    {
        Panels<Rect> p = stock;
        const auto after = [&](const Rect& r) { return r.x + r.w + 2 * m.inset + m.gap; }; // the next frame's panel
        switch (a)
        {
        case Arrangement::Dock:
            break;
        case Arrangement::Corners:
            // The map to the top right, left of the game's menu; the party to the bottom right; the DPS meter and equipment close up after the chat.
            p.map.x   = m.screenW - m.edge - m.inset - p.map.w;
            p.map.y   = m.top + m.inset + m.rise;
            p.dps.x   = after(p.chat);
            p.gear.x  = after(p.dps);
            p.party.x = m.screenW - m.margin - m.inset - p.party.w;
            break;
        case Arrangement::PartyLeft:
            // The party at the left, on top of the chat; the rest stay along the bottom.
            p.party.x = m.margin + m.inset + m.laneW;
            p.party.y = p.chat.y - m.rise - m.inset - m.gap - m.inset - p.party.h;
            break;
        }
        return p;
    }
} // namespace farplaneui::ember::arrange

#endif // FARPLANEUI_ARRANGEMENT_HPP_INCLUDED
