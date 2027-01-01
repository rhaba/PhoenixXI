/**
 * Farplane UI - where the dock's panels go for a screen, a UI scale and each panel's own scale (/fpui scale). A larger panel
 * is part of the sum: the dock grows upward to the tallest and the chat gives up width, so the panels stay side by side.
 * Headless: tools/test_dockarrange.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_DOCKARRANGE_HPP_INCLUDED
#define FARPLANEUI_DOCKARRANGE_HPP_INCLUDED
#pragma once

#include "dockgeometry.hpp"

#include <algorithm>
#include <cmath>

namespace farplaneui::ember::dockarrange
{
    // Each panel's own scale. The chat has none here: its scale is for its text, and its width is what the others leave.
    struct Scales
    {
        float minimap{1}, dps{1}, party{1}, gear{1};
    };

    struct Ask
    {
        float screenW{0}, screenH{0};
        float chatWidth{0.38f}; // the most of the screen the chat takes, before what is left over
        float ui{1};
        int slots{0};       // status icons on the party's left
        bool framed{false}; // the party has its own frame, at the right of the dock (Modern)
        int rows{1};        // in that frame
        Scales scales{};
        bool artRoom{true}; // leave the theme's tileRoom at the top of the dock
    };

    template <typename Rect>
    struct Placed
    {
        Rect dock{}, chat{}, minimap{}, dps{}, inventory{}, equip{}, party{}, buffLane{}, partyFrame{};
        float tileRoom{0}, partyRowH{0};
        float ui{1};     // the UI scale there is room for
        Scales scales{}; // and the panels' own
    };

    constexpr float kChatMin = 420.0f, kScreenPart = 0.6f; // 1080p px, and the most of the screen's height the dock takes
    constexpr float kStep = 0.05f;                         // the setting's own

    // The sizes everything else is placed by, at UI scale `ui`.
    template <typename Theme>
    struct Sizes
    {
        const Theme& t;
        const Ask& a;
        float M, P, G;
        float laneInner, laneReserve;

        Sizes(const Theme& theme, const Ask& ask) : t(theme), a(ask), M(t.S(t.margin)), P(t.S(t.padding)), G(t.S(t.gap))
        {
            // The lane is only as wide as the party's icon count. Extra width goes to the chat.
            laneInner   = a.slots > 0 ? static_cast<float>(a.slots) * (t.iconSize + t.iconGap) - t.iconGap : 0.0f;
            laneReserve = a.slots > 0 ? t.S(t.laneGapLeft) + t.S(laneInner) + t.S(t.laneGapRight) : G;
        }
        // A panel's height at scale 1.
        auto Inner(float ui) const -> float { return t.S(t.dockH * ui) - M - 2 * P; }
        // The tallest panel's. A smaller one leaves the dock as it is.
        auto Tallest(float ui, const Scales& s) const -> float
        {
            return Inner(ui) * std::max({1.0f, s.minimap, s.dps, s.gear, a.framed ? 1.0f : s.party});
        }
        // Equipment: four square cells plus the gil row fill its height (any resolution, aspect or dock height); the width
        // follows. Never smaller than the theme's cell (at a smaller UI, that much smaller), never past 2x it.
        auto EquipW(float innerH, float s) const -> float
        {
            const float gap  = t.S(t.cellGap);
            const float cell = std::clamp((innerH - (t.S(t.gilH) + 2.0f) - 3 * gap) / 4.0f, t.S(t.cell) * std::min(1.0f, s), t.S(t.cell) * 2.0f);
            return 4 * cell + 3 * gap;
        }
        // The width of all but the chat.
        auto Fixed(float ui, const Scales& s) const -> float
        {
            const float inner = Inner(ui);
            return inner * s.minimap + t.S(t.dpsW * ui) * s.dps + t.S(t.partyW * ui) * s.party + EquipW(inner * s.gear, ui * s.gear) + 3 * G +
                   laneReserve + 2 * P + 2 * M;
        }
        auto Fits(float ui, const Scales& s) const -> bool
        {
            const float grown = Tallest(ui, s) - Inner(ui);
            return Fixed(ui, s) + t.S(kChatMin) <= a.screenW && t.S(t.dockH * ui) + grown <= a.screenH * kScreenPart;
        }
        // The panels' scales as far as there is room: the largest comes down first, a step at a time, and none below 1.
        auto Room(float ui, Scales s) const -> Scales
        {
            while (!Fits(ui, s))
            {
                float* most = &s.minimap;
                for (float* other : {&s.dps, &s.party, &s.gear})
                    if (*other > *most)
                        most = other;
                if (*most <= 1.0f)
                    break;
                *most = std::max(1.0f, *most - kStep);
            }
            return s;
        }
    };

    // The party in its own frame at the bottom right: its bottom level with the dock's, only as tall as its rows (a row per
    // member, growing upward), its icon lane on their left. The dock ends left of it; the DPS meter takes the room they leave.
    template <typename Rect, typename Theme>
    void FrameParty(Placed<Rect>& L, const Sizes<Theme>& z)
    {
        const auto& t      = z.t;
        const auto& f      = t.partyFrame;
        const float size   = L.ui * L.scales.party;
        const float left   = z.a.slots > 0 ? t.S(t.laneGapLeft) : 0.0f, right = z.a.slots > 0 ? t.S(t.laneGapRight) : z.G;
        const float rowsW  = (t.S(f.w) - 2 * z.P) * size;
        const float frameW = rowsW + 2 * z.P + z.laneReserve;
        L.partyRowH        = std::floor(t.S(f.rowH * size));
        const float rowsH  = static_cast<float>(z.a.rows) * L.partyRowH;
        const float frameH = std::floor(t.S(f.rowTop) + rowsH + t.S(f.rowBottom));
        L.partyFrame       = Rect{z.a.screenW - z.M - frameW, L.dock.y + L.dock.h - frameH, frameW, frameH};
        L.party            = Rect{L.partyFrame.x + frameW - z.P - rowsW, L.partyFrame.y + t.S(f.rowTop), rowsW, rowsH};
        const float laneX  = L.partyFrame.x + z.P + left;
        L.buffLane         = Rect{laneX, L.party.y, std::max(0.0f, L.party.x - right - laneX), rowsH};
        L.dock.w           = std::max(0.0f, L.partyFrame.x - z.G - L.dock.x);
        L.equip.x          = L.dock.x + L.dock.w - z.P - L.equip.w;
        L.dps.w            = std::max(1.0f, L.equip.x - z.G - L.dps.x);
        L.inventory.w      = L.dps.w;
    }

    // chat | minimap | DPS (bag gauges under it) | party | equipment, one dock along the bottom. The chat and the DPS meter
    // are as tall as the dock; the others keep their shape and stand on its floor.
    template <typename Rect, typename Theme>
    auto Place(const Ask& a, const Theme& t) -> Placed<Rect>
    {
        const Sizes<Theme> z(t, a);
        Placed<Rect> L;
        // The UI scale sizes the dock and its panels together, so they stay side by side and on the screen.
        L.ui     = dockgeo::FitScale(a.ui, [&](float s) { return z.Fits(s, Scales{}); });
        L.scales = z.Room(L.ui, a.scales);
        // The theme's tiles: the dock grows upward by their room, and its contents stay where they are.
        L.tileRoom        = a.artRoom ? std::floor(t.S(t.tileRoom)) : 0.0f;
        const float inner = z.Inner(L.ui), ih = z.Tallest(L.ui, L.scales);
        const float dockY = a.screenH - t.S(t.dockH * L.ui) - L.tileRoom - (ih - inner);
        L.dock            = Rect{z.M, dockY, a.screenW - 2 * z.M, a.screenH - dockY - z.M};
        const float top   = L.dock.y + z.P + L.tileRoom;
        const auto stand  = [&](float x, float w, float h) { return Rect{x, top + ih - h, w, h}; };

        const float mapS = inner * L.scales.minimap, eqH = inner * L.scales.gear, eqW = z.EquipW(eqH, L.ui * L.scales.gear);
        const float partyW = t.S(t.partyW * L.ui) * L.scales.party, dpsW = t.S(t.dpsW * L.ui) * L.scales.dps;
        const float chatW  = std::max(t.S(kChatMin), std::min(std::floor(a.screenW * a.chatWidth), a.screenW - z.Fixed(L.ui, L.scales)));
        L.chat             = Rect{L.dock.x + z.P, top, chatW, ih};
        L.minimap          = stand(L.chat.x + chatW + z.G, mapS, mapS);
        L.dps              = Rect{L.minimap.x + mapS + z.G, top, dpsW, ih};
        L.equip            = stand(L.dock.x + L.dock.w - z.P - eqW, eqW, eqH);
        L.party            = stand(L.equip.x - z.G - partyW, partyW, inner * L.scales.party);
        // The lane, and what is left over to the chat.
        const float laneX = L.dps.x + dpsW + (a.slots > 0 ? t.S(t.laneGapLeft) : 0.0f);
        const float laneR = L.party.x - (a.slots > 0 ? t.S(t.laneGapRight) : z.G);
        const float want  = t.S(z.laneInner);
        const float extra = std::max(0.0f, laneR - laneX - want);
        L.chat.w += extra, L.minimap.x += extra, L.dps.x += extra;
        L.buffLane = Rect{laneX + extra, L.party.y, std::max(0.0f, laneR - laneX - extra), L.party.h};
        const float gauges = 2 * t.S(t.invH) + t.S(t.invStackGap); // two stacked gauges
        L.inventory        = Rect{L.dps.x, top + ih - gauges, L.dps.w, gauges};
        if (a.framed)
            FrameParty(L, z);
        return L;
    }
} // namespace farplaneui::ember::dockarrange

#endif // FARPLANEUI_DOCKARRANGE_HPP_INCLUDED
