// Tests for src/dockgeometry.hpp (the dock at a UI scale, and the party frame moved by the player).
#include "dockgeometry.hpp"

#include <cmath>
#include <cstdio>
#include <string>

namespace
{
    using namespace farplaneui::ember::dockgeo;

    int failures = 0;
    void Check(bool ok, const std::string& what)
    {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    }
    auto Near(float a, float b) -> bool { return std::fabs(a - b) < 0.01f; }

    struct Rect
    {
        float x, y, w, h;
    };
    auto Same(const Rect& a, const Rect& b) -> bool { return Near(a.x, b.x) && Near(a.y, b.y) && Near(a.w, b.w) && Near(a.h, b.h); }
} // namespace

int main()
{
    // The dock takes the UI scale it has room for.
    Check(Near(FitScale(1.25f, [](float) { return true; }), 1.25f), "a scale that fits is used");
    Check(Near(FitScale(1.5f, [](float s) { return s <= 1.201f; }), 1.2f), "one that does not comes down to the largest that does");
    Check(Near(FitScale(1.5f, [](float) { return false; }), 1.0f), "never below the size the player set");
    Check(Near(FitScale(0.75f, [](float) { return false; }), 0.75f), "a smaller UI is not made larger");

    // Members join and leave: the bottom edge stays, at every UI scale.
    for (const float ui : {0.75f, 1.0f, 1.5f})
    {
        float y = 500, h = 38;
        const float bottom = y + h * ui;
        for (const float rows : {6.0f, 2.0f, 1.0f, 3.0f})
        {
            KeepBottom(y, h, rows * 38, ui);
            Check(Near(h, rows * 38) && Near(y + h * ui, bottom), "the moved party keeps its bottom edge");
        }
    }

    // The frame and the icon lane go with the rows.
    const Rect stockParty{1542, 1022, 356, 38}, stockFrame{1380, 988, 530, 82}, stockLane{1400, 1022, 132, 38};
    {
        Rect party = stockParty, frame = stockFrame, lane = stockLane;
        MoveParty(party, frame, lane, stockParty, 0.0f);
        Check(Same(party, stockParty) && Same(frame, stockFrame) && Same(lane, stockLane), "moved nowhere, nothing changes");
        MoveParty(party, frame, lane, Rect{300, 400, 456, 76}, 0.0f);
        Check(Same(party, Rect{300, 400, 456, 76}), "the rows are where the player put them");
        Check(Same(frame, Rect{138, 366, 630, 120}), "the frame keeps its border around them");
        Check(Same(lane, Rect{158, 400, 132, 76}), "the icons keep their width and place beside them");
    }
    {
        Rect party = stockParty, frame = stockFrame, lane = stockLane;
        MoveParty(party, frame, lane, Rect{300, 10, 356, 38}, 12.0f);
        Check(Near(frame.y, 12.0f) && Near(party.y, 46.0f) && Near(lane.y, 46.0f), "the title stays on the screen");
    }

    // The dock makes room for a moved frame at its right end, and only there.
    {
        const Rect dock{10, 845, 1900, 225};
        const auto end = [&](const Rect& frame) { return DockEnd(1370.0f, 1166.0f, 906.0f, 160.0f, 16.0f, 220.0f, frame, dock); };
        Check(Near(end(Rect{1427, 988, 483, 82}), 1411.0f), "a frame further right: the dock grows to it");
        Check(Near(end(Rect{1320, 988, 590, 82}), 1304.0f), "a frame further left: the dock ends short of it");
        Check(Near(end(Rect{1100, 988, 610, 82}), 1370.0f), "not past the DPS meter's room");
        Check(Near(end(Rect{1300, 300, 610, 82}), 1370.0f), "a frame up the screen leaves the dock alone");
        Check(Near(end(Rect{300, 988, 500, 82}), 1370.0f), "as does one over the chat");
    }

    // Panels: each in its own frame, the side rail above those along the bottom.
    {
        Check(Same(Union(Rect{10, 20, 30, 40}, Rect{50, 0, 10, 10}), Rect{10, 0, 50, 60}), "a union holds both");
        Check(Same(Union(Rect{}, Rect{5, 6, 7, 8}), Rect{5, 6, 7, 8}), "an empty rect adds nothing");
        Check(Same(PanelFrame(Rect{100, 900, 300, 150}, 6, 16), Rect{94, 878, 312, 178}), "a frame is around the panel and its tiles");
        Check(Same(PanelFrame(Rect{100, 900, 0, 150}, 6, 16), Rect{}), "an empty panel has none");
        const Rect frames[] = {{10, 860, 600, 210}, {620, 870, 200, 200}, {1500, 300, 300, 200}, {}};
        Check(Near(RailFloor(frames, 1080.0f), 860.0f), "the rail stops above the frames along the bottom");
        const Rect high[] = {{10, 100, 600, 210}};
        Check(Near(RailFloor(high, 1080.0f), 1080.0f), "and goes down to the screen when they are elsewhere");
    }

    // The Modern layout at 1440p, two in the party: the rolls stand on the party's frame, level with the dock beside it.
    {
        const Rect dock{13, 1127, 1960, 300}, party{1994, 1267, 553, 160}, rolls{2308, 1136, 239, 123};
        Check(!Within(dock, rolls) && !Within(party, rolls), "the rolls are in neither, so they have a background");
        Check(Within(dock, Rect{1700, 1143, 257, 268}), "the equipment is in the dock");
        Check(Within(party, Rect{2010, 1312, 521, 101}), "the party is in its frame");
        Check(Within(dock, Rect{12.5f, 1126.5f, 1960, 300}) && !Within(Rect{}, Rect{}), "to a pixel, and nothing is in an empty frame");
    }

    // Resting, XP and your status icons: a place round-trips, and a moved one keeps the height it is given.
    {
        const Rect pill{1012, 1180, 280, 61};
        const Rect logical = ToPlace<Rect>(pill, 1440.0f / 1080.0f, 1.25f);
        Check(Same(logical, Rect{759, 885, 168, 36.6f}), "a place is 1080p, without the UI scale");
        Check(Same(FromPlace(logical, pill, 1440.0f / 1080.0f, 1.25f), pill), "and comes back where it was");
        const Rect moved = FromPlace(Rect{100, 200, 300, 999}, pill, 1.0f, 1.0f);
        Check(Same(moved, Rect{100, 200, 300, 61}), "a moved one keeps the layout's height");
    }

    // A panel's own scale: it grows right and down, and stays on the screen. The dock's contents end 22 px above its bottom.
    {
        const auto keep = [](const Rect& r, float w, float h) { return KeepOnScreen(r, w, h, 1920.0f, 1080.0f, 22.0f); };
        Check(Same(keep(Rect{22, 857, 783, 241}, 653, 201), Rect{22, 817, 783, 241}), "the dock's chat at 1.2 keeps its bottom edge");
        Check(Same(keep(Rect{1542, 1022, 427, 38}, 356, 38), Rect{1471, 1022, 427, 38}), "the party at 1.2 keeps its right edge");
        Check(Same(keep(Rect{1727, 12, 265, 42}, 177, 28), Rect{1639, 12, 265, 42}), "nor does the network readout go off the right");
        Check(Same(keep(Rect{22, 857, 653, 201}, 653, 201), Rect{22, 857, 653, 201}), "at 1 nothing moves");
        Check(Same(keep(Rect{22, 857, 490, 151}, 653, 201), Rect{22, 857, 490, 151}), "nor at a smaller scale");
        Check(Same(keep(Rect{300, 300, 783, 241}, 653, 201), Rect{300, 300, 783, 241}), "one with room grows in place");
        Check(Same(keep(Rect{1600, 1000, 783, 241}, 653, 201), Rect{1470, 960, 783, 241}), "one the player put over the edge goes no further out");
        Check(Same(keep(Rect{10, 5, 2400, 1300}, 1600, 870), Rect{0, 0, 2400, 1300}), "one larger than the screen keeps its top left corner");
        Check(Same(keep(Rect{-100, 300, 783, 241}, 653, 201), Rect{-100, 300, 783, 241}), "one over the left edge stays there");
    }

    // The target, resting and XP bars, centred over the dock: a larger UI's keep clear of the compass.
    {
        const auto left = [](float ui, float screenW, float clearX) {
            const float bars = 1110.0f * ui, gaps = 24.0f * ui;
            return (screenW - bars * CentredRowFit(bars, gaps, 1134.0f, screenW, clearX, 0.5f) - gaps) * 0.5f;
        };
        Check(Near(left(1.0f, 1920, 388), 393.0f), "at scale 1 the row is as it was");
        Check(Near(left(1.5f, 1920, 388), 388.0f), "at 1.5 it stops at the compass");
        Check(Near(left(1.0f, 1440, 388), 153.0f), "a narrow screen's row is as it was at scale 1");
        Check(Near(left(1.5f, 1440, 388), 153.0f), "and grows no further over the compass");
        Check(Near(left(1.5f, 2560, 388), 429.5f), "a wide screen has room for all of it");
        Check(Near(CentredRowFit(3000, 24, 1134, 1920, 388, 0.5f), 0.5f), "the bars keep half their width");
    }

    // The party's picture in the Panels layout: inside its panel, under the members, at each size of party and panel.
    for (const float k : {1.0f, 4.0f / 3.0f, 2.0f})
        for (const float ui : {0.75f, 1.0f, 1.2f, 1.5f})
        {
            const Rect party{100, 800 * k, 410 * k * ui, 201 * k * ui};
            const Rect frame = PanelFrame(party, 6 * k, 0.0f);
            float last       = 1000 * k;
            for (int rows = 1; rows <= 6; ++rows)
            {
                const float end = party.y + party.h * static_cast<float>(rows) / 6;
                const Rect at   = UnderRows(frame, end, k, 4 * k, 104 * k, 48 * k);
                Check(at.w == 0 || (at.y >= end && at.y >= frame.y && at.y + at.h <= frame.y + frame.h && at.x >= frame.x && at.x + at.w <= frame.x + frame.w),
                    "the picture is in the panel, under the rows");
                Check(at.h <= last, "and gives way as members join");
                Check(rows != 1 || at.h >= 100 * k, "one member leaves it its size");
                Check(rows != 6 || at.w == 0, "a full party leaves it no room");
                last = at.h;
            }
        }

    // The Farplane themes' emblem on the painting: clear of the compass, its ribbon and the bars, in both docks. The sums for
    // those are mod_compass.cpp's and PlaceTopPills'.
    for (const float screenH : {1080.0f, 1440.0f, 2160.0f})
        for (const float ui : {0.75f, 1.0f, 1.25f, 1.5f})
            for (const float compass : {0.6f, 1.0f, 1.5f, 2.0f})
                for (const bool modern : {false, true})
                {
                    const float k = screenH / 1080.0f, screenW = 1920 * k, dockY = screenH - 300 * k, top = dockY - 132 * k;
                    const float dockW = (modern ? 1250.0f : 1900.0f) * k, line = 17, pill = std::round(22 * k * compass);
                    const float h = 52 * compass + line + 8 + pill + 6, y = dockY + 12 * k - h - 8, x = 22 * k;
                    const Rect rose{x + 23 * compass - line / 2, y, 104 * compass + line, h - pill - 6};
                    const Rect ribbon{x, y + h - pill, 10 * k + dockW - x, pill};
                    const float barX = std::max(modern ? 390 * k : 0.0f, std::min(402 * k, (screenW - 1134 * k * ui) / 2));
                    const float barY = dockY - (61 + 46 * (ui - 1)) * k;
                    const Rect taken[] = {rose, ribbon, Rect{std::max(barX, 390 * k), barY, 1134 * k, 46 * k * ui}, Rect{}, Rect{}};
                    const Rect in{24 * k, top, dockW - 28 * k, 132 * k};
                    const Rect at = ClearSpot(in, 84 * k, 48 * k, 8 * k, taken);
                    const std::string name = std::to_string(screenH) + " ui " + std::to_string(ui) + " compass " + std::to_string(compass);
                    Check(at.w >= 48 * k && at.x >= in.x && at.y >= top && at.y + at.h <= dockY, "the emblem is on the painting: " + name);
                    for (const Rect& t : taken)
                        Check(t.w <= 0 || at.x >= t.x + t.w || at.x + at.w <= t.x || at.y >= t.y + t.h || at.y + at.h <= t.y, "the emblem covers nothing: " + name);
                    Check(compass > 1.0f || Near(at.w, 84 * k), "at its full size beside a compass of the stock size: " + name);
                    Check(at.x < 390 * k, "and beside the compass, left of the bars: " + name);
                }
    {
        const Rect in{0, 0, 400, 100};
        Check(Same(ClearSpot(in, 80, 40, 8, {Rect{}, Rect{}}), Rect{0, 20, 80, 80}), "with the compass off, the left end of the dock");
        Check(ClearSpot(in, 80, 40, 8, {Rect{0, 0, 400, 100}}).w == 0, "no room, no emblem");
    }

    if (failures == 0)
        std::printf("dock geometry: ok\n");
    return failures == 0 ? 0 : 1;
}
