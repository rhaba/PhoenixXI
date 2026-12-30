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

    if (failures == 0)
        std::printf("dock geometry: ok\n");
    return failures == 0 ? 0 : 1;
}
