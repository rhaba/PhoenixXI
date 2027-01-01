/**
 * Farplane UI - sums for the dock's panels: how far the UI scale can enlarge the dock, and the party's own frame when the
 * player has moved it. Headless: tools/test_dockgeometry.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_DOCKGEOMETRY_HPP_INCLUDED
#define FARPLANEUI_DOCKGEOMETRY_HPP_INCLUDED
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace farplaneui::ember::dockgeo
{
    // The UI scale the dock is laid out at: `wanted`, or the largest one below it that `fits`. Never less than 1 for want of
    // room: at 1 the dock is the size the player set.
    template <typename Fits>
    auto FitScale(float wanted, Fits&& fits) -> float
    {
        constexpr float kStep = 0.05f; // the setting's own
        while (wanted > 1.0f && !fits(wanted))
            wanted = std::max(1.0f, wanted - kStep);
        return wanted;
    }

    // How much the bars in the centred row over the dock are narrowed, so that a larger UI's row starts no further left than
    // `clearX`, where the compass and its ribbon end, or than the row does at scale 1 (`plainW` wide), whichever is further
    // left. `gaps` is the room between the bars, which they keep. Never less than `minFit`.
    inline auto CentredRowFit(float bars, float gaps, float plainW, float screenW, float clearX, float minFit) -> float
    {
        const float start = std::min(clearX, (screenW - plainW) * 0.5f);
        const float room  = screenW - 2.0f * start - gaps;
        return bars <= room || bars <= 0.0f ? 1.0f : std::max(minFit, room / bars);
    }

    // A party frame grows upward as members join, so one the player placed keeps its bottom edge. y and h are the place, in
    // logical px; `sizeMul` is the UI scale, which the size has yet to be multiplied by and the position does not.
    inline void KeepBottom(float& y, float& h, float newH, float sizeMul)
    {
        y += (h - newH) * sizeMul;
        h = newH;
    }

    // Puts the party's rows at `to`, with the frame and the status icon lane around them as they were. The frame's top stays
    // at `minTop` or lower, or a party that fills up would push its title off the screen.
    template <typename Rect>
    void MoveParty(Rect& party, Rect& frame, Rect& lane, const Rect& to, float minTop)
    {
        const float left = party.x - frame.x, top = party.y - frame.y;
        const float right  = frame.x + frame.w - (party.x + party.w);
        const float bottom = frame.y + frame.h - (party.y + party.h);
        const float laneX  = lane.x - party.x;
        party              = to;
        party.y            = std::max(party.y, minTop + top);
        frame.x = party.x - left, frame.y = party.y - top;
        frame.w = party.w + left + right, frame.h = party.h + top + bottom;
        lane.x = party.x + laneX, lane.y = party.y, lane.h = party.h;
    }

    // Where the dock ends with a moved party frame: as with the stock one, short of the frame by `gap`, when the frame stands
    // over the dock's right end (past where the equipment starts). The room comes off the DPS meter, which keeps `dpsMin`.
    // Anywhere else the dock keeps `right`: the player put the frame over it.
    template <typename Rect>
    auto DockEnd(float right, float equipX, float dpsX, float dpsMin, float gap, float equipRoom, const Rect& frame, const Rect& dock) -> float
    {
        const bool overDock = frame.y + frame.h > dock.y && frame.y < dock.y + dock.h;
        if (!overDock || frame.x + frame.w <= equipX || frame.x < dpsX + dpsMin + equipRoom + gap)
            return right;
        return frame.x - gap;
    }

    // The smallest rect around both, or the other where one is empty.
    template <typename Rect>
    auto Union(const Rect& a, const Rect& b) -> Rect
    {
        if (a.w <= 0.0f || a.h <= 0.0f)
            return b;
        if (b.w <= 0.0f || b.h <= 0.0f)
            return a;
        const float x = std::min(a.x, b.x), y = std::min(a.y, b.y);
        return Rect{x, y, std::max(a.x + a.w, b.x + b.w) - x, std::max(a.y + a.h, b.y + b.h) - y};
    }

    // `in` lies within `frame`, to a pixel. False for an empty frame.
    template <typename Rect>
    auto Within(const Rect& frame, const Rect& in) -> bool
    {
        return frame.w > 0.0f && frame.h > 0.0f && in.x >= frame.x - 1.0f && in.y >= frame.y - 1.0f && in.x + in.w <= frame.x + frame.w + 1.0f &&
               in.y + in.h <= frame.y + frame.h + 1.0f;
    }

    // A panel's own frame in the Panels layout: `inset` around what it draws, and `rise` above it, the room for the theme's
    // tiles. Empty for an empty panel.
    template <typename Rect>
    auto PanelFrame(const Rect& r, float inset, float rise) -> Rect
    {
        if (r.w <= 0.0f || r.h <= 0.0f)
            return Rect{};
        return Rect{r.x - inset, r.y - inset - rise, r.w + 2 * inset, r.h + 2 * inset + rise};
    }

    // Where the side rail stops in the Panels layout: above the frames along the screen's bottom (ending in its lowest
    // quarter), so it stays clear of them wherever the player puts them; the screen's bottom when none is there.
    template <typename Frames>
    auto RailFloor(const Frames& frames, float screenH) -> float
    {
        float floor = screenH;
        for (const auto& f : frames)
            if (f.w > 0.0f && f.h > 0.0f && f.y + f.h > screenH * 0.75f)
                floor = std::min(floor, f.y);
        return floor;
    }

    // A place is saved in 1080p logical px, its size without the UI scale (`sizeMul`), so it stays put when either changes.
    template <typename Out, typename In>
    auto ToPlace(const In& screen, float k, float sizeMul) -> Out
    {
        return Out{screen.x / k, screen.y / k, screen.w / (k * sizeMul), screen.h / (k * sizeMul)};
    }
    // And back on the screen, for a panel the player moved. Only its width: the height is what the layout gave it, a pill's or
    // a party row's.
    template <typename Rect, typename Place>
    auto FromPlace(const Place& place, Rect r, float k, float sizeMul) -> Rect
    {
        // Rounded, not floored: 1012 px at 1440p is 759 logical, and 759 * 4/3 comes back a hair under 1012.
        r.x = std::round(place.x * k);
        r.y = std::round(place.y * k);
        r.w = std::max(1.0f, std::round(place.w * k * sizeMul));
        return r;
    }

    // Where a picture goes in a panel's frame under its rows, which end at `rowsEnd`: along the bottom, inside a border of
    // `edge`, up to `most` tall. Empty when less than `least` is free: a full party has no picture.
    template <typename Rect>
    auto UnderRows(const Rect& frame, float rowsEnd, float edge, float gap, float most, float least) -> Rect
    {
        const float end = frame.y + frame.h - edge, h = std::min(most, end - std::max(frame.y + edge, rowsEnd) - gap);
        return h < least || frame.w <= 2 * edge ? Rect{} : Rect{frame.x + edge, end - h, frame.w - 2 * edge, h};
    }

    // Where a square picture stands in the strip `in` and touches nothing in `taken` (empty ones don't count): as far left as
    // it can, then as low. It is `size` big, or smaller where only that fits; no width when not even `least` does.
    template <typename Rect, size_t N>
    auto ClearSpot(const Rect& in, float size, float least, float gap, const Rect (&taken)[N]) -> Rect
    {
        const auto there = [](const Rect& t) { return t.w > 0.0f && t.h > 0.0f; };
        for (float d = size; d >= least; d -= std::max(1.0f, size / 24.0f))
        {
            const float floorY = in.y + in.h - d;
            Rect best{};
            const auto attempt = [&](float x, float y) {
                if (x < in.x || x + d > in.x + in.w || y < in.y || y > floorY)
                    return;
                for (const Rect& t : taken)
                    if (there(t) && x < t.x + t.w + gap && x + d + gap > t.x && y < t.y + t.h + gap && y + d + gap > t.y)
                        return;
                if (best.w <= 0.0f || x < best.x || (x == best.x && y > best.y))
                    best = Rect{x, y, d, d};
            };
            const auto column = [&](float x) {
                attempt(x, floorY);
                for (const Rect& t : taken)
                    if (there(t))
                        attempt(x, t.y - gap - d);
            };
            column(in.x);
            for (const Rect& t : taken)
                if (there(t))
                    column(t.x + t.w + gap);
            if (best.w > 0.0f)
                return best;
        }
        return Rect{};
    }

    // A scale enlarges a panel to the right and down from its place. Where that would take it off the screen, it moves back
    // to `inset` from the edge, or to where it ended at scale 1 (`plainW` by `plainH`) when that is further out: the player
    // put it there. The saved place stays, so a smaller scale puts it back.
    template <typename Rect>
    auto KeepOnScreen(Rect r, float plainW, float plainH, float screenW, float screenH, float inset) -> Rect
    {
        const auto back = [inset](float at, float size, float plain, float screen) {
            const float over = at + size - std::max(screen - inset, at + plain);
            return at - std::clamp(over, 0.0f, std::max(0.0f, at)); // no further than the left or top edge
        };
        r.x = back(r.x, r.w, plainW, screenW);
        r.y = back(r.y, r.h, plainH, screenH);
        return r;
    }
} // namespace farplaneui::ember::dockgeo

#endif // FARPLANEUI_DOCKGEOMETRY_HPP_INCLUDED
