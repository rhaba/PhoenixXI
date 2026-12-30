#pragma once
// The game's own map pages for a zone, and where a place in the world falls on one (pure, tested by tools/test_skillup.cpp).
// Pages are 512 units wide; the calibration is the game's map table's (src/modules/mod_minimap.cpp).

#include <cstdint>
#include <vector>

namespace farplaneui::zonemap
{
    constexpr float kPageSize = 512.0f;

    struct Page
    {
        uint32_t file{0};    // its picture's DAT file id
        int32_t floor{0};    // the game's floor number for it
        float scale{0};      // map units per world unit
        float offX{0}, offY{0};
    };

    // Where a world position is on the page, in map units. False when it's off the page.
    inline auto Place(const Page& p, float x, float y, float& u, float& v) -> bool
    {
        u = x * p.scale - p.offX;
        v = -y * p.scale - p.offY;
        return u >= 0.0f && v >= 0.0f && u < kPageSize && v < kPageSize;
    }

    // The page that shows the most of `places` (the first of equals), 0 when there are no pages. `floors`: each place's floor
    // where the game told it (below 0: not known, any page it fits on will do).
    template <typename Point>
    auto BestPage(const std::vector<Page>& pages, const std::vector<Point>& places, const std::vector<int32_t>& floors) -> size_t
    {
        size_t best = 0, most = 0;
        for (size_t i = 0; i < pages.size(); ++i)
        {
            size_t shown = 0;
            float u = 0, v = 0;
            for (size_t n = 0; n < places.size(); ++n)
            {
                const int32_t floor = n < floors.size() ? floors[n] : -1;
                if ((floor < 0 || floor == pages[i].floor) && Place(pages[i], places[n].x, places[n].y, u, v))
                    ++shown;
            }
            if (shown > most)
                most = shown, best = i;
        }
        return best;
    }
} // namespace farplaneui::zonemap
