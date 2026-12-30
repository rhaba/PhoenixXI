// The tour card's room and its list of patch notes. A version with many notes made the card as tall as the screen, and the
// dock, which draws over it, hid the card's own buttons. Pure: tools/test_tourlist.cpp checks it.
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace farplaneui::tourlist
{
    // A panel the player drew up the screen must not squeeze the card away: it keeps this much of the screen's height.
    inline constexpr float kLeastFloor = 0.6f;

    // Where the card must end: above whatever stands along the screen's bottom (`rects`: the dock's frames and the pills).
    template <typename Rects>
    auto Floor(const Rects& rects, float screenH) -> float
    {
        float floor = screenH;
        for (const auto& r : rects)
            if (r.w > 0.0f && r.h > 0.0f && r.y + r.h > screenH * kLeastFloor)
                floor = std::min(floor, r.y);
        return std::max(floor, screenH * kLeastFloor);
    }

    // The rows [first, last) of a list that fit in `room`, starting at row `top` or as near it as leaves no empty space.
    struct View
    {
        size_t first{0}, last{0};
        float height{0};
    };
    inline auto Fit(const std::vector<float>& rows, float room, size_t top) -> View
    {
        if (rows.empty())
            return {};
        View v{rows.size() - 1, rows.size(), rows.back()};
        while (v.first > 0 && v.height + rows[v.first - 1] <= room) // the last page
            v.height += rows[--v.first];
        if (top >= v.first)
            return v;
        v = {top, top + 1, rows[top]};
        while (v.last < rows.size() && v.height + rows[v.last] <= room)
            v.height += rows[v.last++];
        return v;
    }
} // namespace farplaneui::tourlist
