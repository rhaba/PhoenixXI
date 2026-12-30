// Tests for src/usability/tour_list.hpp: a tour card with a long list ends above the dock, and every note can be read.
#include "data/patchnotes.hpp"
#include "usability/tour_list.hpp"

#include <array>
#include <cstdio>
#include <string>

namespace
{
    int g_failed = 0;
    void Check(bool ok, const char* what)
    {
        if (!ok)
        {
            std::printf("FAIL: %s\n", what);
            ++g_failed;
        }
    }
    struct Rect { float x, y, w, h; };
} // namespace

auto main() -> int
{
    using namespace farplaneui::tourlist;

    // Bastok Markets at 1440p, as the card was covered: the pills stand on the dock.
    const std::array<Rect, 4> bottom{{{15, 1128, 1757, 297}, {520, 1045, 497, 60}, {1033, 1045, 232, 60}, {1796, 1320, 749, 105}}};
    Check(Floor(bottom, 1440) == 1045, "the card ends above the pills, which stand on the dock");
    Check(Floor(std::array<Rect, 2>{{{0, 0, 0, 0}, {900, 20, 300, 60}}}, 1440) == 1440, "a hidden panel and one at the top leave the whole screen");
    Check(Floor(std::array<Rect, 1>{{{0, 100, 400, 1300}}}, 1440) == 1440 * kLeastFloor, "a panel as tall as the screen leaves the card its room");

    // This version's notes, one row each, and a heading per group.
    std::vector<float> rows;
    std::string heading;
    for (const auto& l : farplaneui::patchnotes::kLines)
    {
        if (heading != l.heading)
            rows.push_back(22), heading = l.heading;
        rows.push_back(15);
    }
    for (int i = 0; i < 40; ++i)
        rows.push_back(15); // a version with many more
    constexpr float kRoom = 360;
    std::vector<bool> seen(rows.size());
    bool fits = true, full = true;
    for (size_t top = 0; top < rows.size() + 5; ++top)
    {
        const View v = Fit(rows, kRoom, top);
        float h = 0;
        for (size_t i = v.first; i < v.last; ++i)
            h += rows[i], seen[i] = true;
        fits = fits && h == v.height && h <= kRoom;
        full = full && kRoom - h < 22; // no row more would fit
    }
    Check(fits, "the rows shown fit the room");
    Check(full, "the room is used, also at the end of the list");
    Check(std::find(seen.begin(), seen.end(), false) == seen.end(), "every row can be scrolled to");
    Check(Fit(rows, kRoom, 0).first == 0 && Fit(rows, kRoom, 9999).last == rows.size(), "from the first row to the last");

    const View few = Fit({22, 15, 15}, kRoom, 7);
    Check(few.first == 0 && few.last == 3 && few.height == 52, "a short list is whole and does not scroll");
    Check(Fit({}, kRoom, 3).last == 0, "no list");
    Check(Fit({15, 15}, 5, 1).last == 2 && Fit({15, 15}, 5, 0).last == 1, "a row shows even with too little room");

    if (g_failed == 0)
        std::printf("tour list tests passed\n");
    return g_failed == 0 ? 0 : 1;
}
