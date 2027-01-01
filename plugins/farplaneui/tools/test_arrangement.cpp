// Tests for src/arrangement.hpp: each starting arrangement fits the screen, with nothing over anything else, at the screen
// sizes players use. The dock's own places are worked out here as ComputeEmberLayout does, with the theme's defaults
// (src/ember.hpp: margin 10, padding 12, gap 16, dock 235, DPS 200, party 410, cells 32 + 4, gil 20, eight icons).
#include "arrangement.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace
{
    using namespace farplaneui::ember::arrange;

    int failures = 0;
    void Check(bool ok, const std::string& what)
    {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    }

    struct Rect
    {
        float x, y, w, h;
    };

    // The dock's panels at W x H, and the room the Panels layout gives their frames. tileRoom: Whitegate's 16, 40 under a picture, else 0; their
    // bands of tiles are 18 and 44 tall.
    auto Stock(float W, float H, float tileRoomL, Room& room) -> Panels<Rect>
    {
        const float s = H / 1080.0f;
        const auto S  = [&](float v) { return v * s; };
        const float M = S(10), P = S(12), G = S(16), tileRoom = std::floor(S(tileRoomL));
        const float dockY = H - S(235) - tileRoom;
        const Rect dock{M, dockY, W - 2 * M, H - dockY - M};
        const float top = dock.y + P + tileRoom, ih = dock.h - 2 * P - tileRoom;
        const float laneInner = 8 * (18 + 2) - 2, laneReserve = S(16) + S(laneInner) + S(10);
        const float cell = std::clamp((ih - (S(20) + 2) - 3 * S(4)) / 4, S(32), S(64)), eqW = 4 * cell + 3 * S(4);
        const float fixed = ih + S(200) + S(410) + eqW + 3 * G + laneReserve + 2 * P + 2 * M;
        Panels<Rect> p;
        p.chat  = Rect{dock.x + P, top, std::max(S(420), std::min(std::floor(W * 0.38f), W - fixed)), ih};
        p.map   = Rect{p.chat.x + p.chat.w + G, top, ih, ih};
        p.dps   = Rect{p.map.x + p.map.w + G, top, S(200), ih};
        p.gear  = Rect{dock.x + dock.w - P - eqW, top, eqW, ih};
        p.party = Rect{p.gear.x - G - S(410), top, S(410), ih};
        const float laneX = p.dps.x + p.dps.w + S(16), laneRight = p.party.x - S(10);
        if (const float extra = laneRight - laneX - S(laneInner); extra > 0) // the chat takes what the lane doesn't need
            p.chat.w += extra, p.map.x += extra, p.dps.x += extra;
        // As ComputeEmberLayout and the host give it: a 6 px border, room for the tiles above, the dock's gap between.
        const float inset = std::floor(S(6));
        const float band  = tileRoomL > 0 ? std::round(3 * s) + std::round((tileRoomL > 16 ? 44 : 18) * s) + std::max(1.0f, std::floor(s)) + S(2) - inset : 0.0f;
        room = Room{W, H, inset, std::max(tileRoom, band), G - 2 * inset, S(laneInner) + S(10), M, S(kMenuClear), S(64)};
        return p;
    }
} // namespace

int main()
{
    Arrangement a{};
    Check(Parse("corners", a) && a == Arrangement::Corners, "'corners' is Corners");
    Check(Parse("LEFT", a) && a == Arrangement::PartyLeft, "'left' is Party left, in any case");
    Check(!Parse("party left", a) && a == Arrangement::PartyLeft, "a label is not a name, and leaves the answer alone");

    const struct
    {
        float w, h;
    } screens[] = {{1920, 1080}, {2560, 1440}, {3440, 1440}};
    for (const auto& sc : screens)
        for (const float tiles : {0.0f, 16.0f, 40.0f})
        {
            Room room{};
            const Panels<Rect> stock = Stock(sc.w, sc.h, tiles, room);
            const std::string at     = " at " + std::to_string(static_cast<int>(sc.w)) + "x" + std::to_string(static_cast<int>(sc.h)) +
                                   (tiles > 16 ? " with a skyline" : tiles > 0 ? " with tiles" : "");
            for (const Info& info : kArrangements)
            {
                const Panels<Rect> p = Arrange(info.arrangement, stock, room);
                Check(Fits(Frames(p, room), sc.w, sc.h), std::string(info.label) + " fits, nothing over anything" + at);
                Check(p.party.w == stock.party.w && p.party.h == stock.party.h && p.chat.w == stock.chat.w, std::string(info.label) + " keeps the sizes" + at);
            }
            const Panels<Rect> corners = Arrange(Arrangement::Corners, stock, room);
            Check(corners.map.y < sc.h * 0.25f && corners.map.x > sc.w * 0.75f, "Corners puts the map at the top right" + at);
            Check(corners.map.x + corners.map.w + room.inset <= sc.w - 125.0f * sc.h / 1080.0f - 1.0f,
                "Corners keeps the map's frame left of the game's menu column" + at);
            Check(corners.party.x + corners.party.w + room.inset + room.margin >= sc.w - 1.0f, "and the party at the right edge" + at);
            const Panels<Rect> left = Arrange(Arrangement::PartyLeft, stock, room);
            Check(left.party.x < sc.w * 0.25f && left.party.y + left.party.h < stock.chat.y, "Party left puts the party over the chat" + at);
        }

    // A full party is the dock's height in Panels, as it is here: one taller than the room above the chat would not fit.
    {
        Room room{};
        Panels<Rect> stock = Stock(1920, 1080, 0, room);
        stock.party.h      = 900;
        Check(!Fits(Frames(Arrange(Arrangement::PartyLeft, stock, room), room), 1920, 1080), "a party too tall for the left side is caught");
    }

    if (failures == 0)
        std::printf("arrangement: ok\n");
    return failures == 0 ? 0 : 1;
}
