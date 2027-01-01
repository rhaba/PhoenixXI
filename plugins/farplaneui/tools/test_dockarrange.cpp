// Tests for src/dockarrange.hpp: at scale 1 the dock is what it was before panels' scales were in the sum, and at any other
// its panels stay side by side and on the screen.
#include "dockarrange.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace
{
    using namespace farplaneui::ember;
    using dockarrange::Ask;
    using dockarrange::Scales;

    int failures = 0;
    void Check(bool ok, const std::string& what)
    {
        if (ok)
            return;
        if (++failures <= 20)
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }

    struct Rect
    {
        float x{0}, y{0}, w{0}, h{0};
    };
    auto Same(const Rect& a, const Rect& b, float by = 0.02f) -> bool
    {
        return std::fabs(a.x - b.x) < by && std::fabs(a.y - b.y) < by && std::fabs(a.w - b.w) < by && std::fabs(a.h - b.h) < by;
    }
    auto Right(const Rect& r) -> float { return r.x + r.w; }
    auto Bottom(const Rect& r) -> float { return r.y + r.h; }

    // ember::Theme's sizes (ember.hpp needs Direct3D).
    struct Theme
    {
        struct
        {
            float w{380}, rowH{38}, rowTop{34}, rowBottom{10};
        } partyFrame;
        float margin{10}, padding{12}, gap{16}, dpsW{200}, invH{19}, invStackGap{3}, partyW{410};
        float laneGapLeft{16}, laneGapRight{10}, iconSize{18}, iconGap{2}, cell{32}, cellGap{4}, gilH{20}, dockH{235}, tileRoom{0};
        float scale{1};
        auto S(float v) const -> float { return v * scale; }
    };
    using Placed = dockarrange::Placed<Rect>;

    // The sums as they were in ComputeEmberLayout and PartyFrameLayout up to 3.40, which knew the UI scale alone.
    auto Before(const Ask& a, const Theme& t) -> Placed
    {
        Placed L;
        const float M = t.S(t.margin), P = t.S(t.padding), G = t.S(t.gap);
        L.tileRoom = std::floor(t.S(t.tileRoom));
        const int slots         = a.slots;
        const float laneInnerPx = slots > 0 ? static_cast<float>(slots) * (t.iconSize + t.iconGap) - t.iconGap : 0.0f;
        const float laneReserve = slots > 0 ? t.S(t.laneGapLeft) + t.S(laneInnerPx) + t.S(t.laneGapRight) : G;
        const float cellGap     = t.S(t.cellGap);
        const auto equipW       = [&](float innerH, float s) {
            const float cell = std::clamp((innerH - (t.S(t.gilH) + 2.0f) - 3 * cellGap) / 4.0f, t.S(t.cell) * std::min(1.0f, s), t.S(t.cell) * 2.0f);
            return 4 * cell + 3 * cellGap;
        };
        const auto fixedW = [&](float s) {
            const float innerH = t.S(t.dockH * s) - M - 2 * P;
            return innerH + t.S(t.dpsW * s) + t.S(t.partyW * s) + equipW(innerH, s) + 3 * G + laneReserve + 2 * P + 2 * M;
        };
        const float chatMin = t.S(420);
        const float ui = dockgeo::FitScale(a.ui, [&](float s) { return fixedW(s) + chatMin <= a.screenW && t.S(t.dockH * s) <= a.screenH * 0.6f; });
        const float dockY = a.screenH - t.S(t.dockH * ui) - L.tileRoom;
        L.dock = Rect{M, dockY, a.screenW - 2 * M, a.screenH - dockY - M};
        const float top = L.dock.y + P + L.tileRoom, ih = L.dock.h - 2 * P - L.tileRoom;
        const float eqW = equipW(ih, ui), dpsW = t.S(t.dpsW * ui), partyW = t.S(t.partyW * ui);
        const float chatW = std::max(chatMin, std::min(std::floor(a.screenW * a.chatWidth), a.screenW - fixedW(ui)));
        L.chat      = Rect{L.dock.x + P, top, chatW, ih};
        L.minimap   = Rect{L.chat.x + L.chat.w + G, top, ih, ih};
        L.dps       = Rect{L.minimap.x + L.minimap.w + G, top, dpsW, ih};
        const float invBlock = 2 * t.S(t.invH) + t.S(t.invStackGap);
        L.inventory = Rect{L.dps.x, top + ih - invBlock, L.dps.w, invBlock};
        L.equip     = Rect{L.dock.x + L.dock.w - P - eqW, top, eqW, ih};
        L.party     = Rect{L.equip.x - G - partyW, top, partyW, ih};
        const float laneRight = slots > 0 ? L.party.x - t.S(t.laneGapRight) : L.party.x - G;
        L.buffLane = Rect{L.dps.x + L.dps.w + (slots > 0 ? t.S(t.laneGapLeft) : 0.0f), top, 0, ih};
        float gap = laneRight - L.buffLane.x;
        const float want = t.S(laneInnerPx);
        if (gap > want)
        {
            const float extra = gap - want;
            L.chat.w += extra, L.minimap.x += extra, L.dps.x += extra, L.inventory.x += extra, L.buffLane.x += extra;
            gap = want;
        }
        L.buffLane.w = std::max(0.0f, gap);
        if (!a.framed)
            return L;
        const auto& f = t.partyFrame;
        const float rowH = std::floor(t.S(f.rowH * ui)), rowsW = (t.S(f.w) - 2 * P) * ui, frameW = rowsW + 2 * P + laneReserve;
        L.partyRowH = rowH;
        const float frameH = std::floor(t.S(f.rowTop) + static_cast<float>(a.rows) * rowH + t.S(f.rowBottom));
        L.partyFrame = Rect{a.screenW - M - frameW, L.dock.y + L.dock.h - frameH, frameW, frameH};
        L.party      = Rect{L.partyFrame.x + frameW - P - rowsW, L.partyFrame.y + t.S(f.rowTop), rowsW, static_cast<float>(a.rows) * rowH};
        const float laneL = L.partyFrame.x + P + (slots > 0 ? t.S(t.laneGapLeft) : 0.0f);
        L.buffLane  = Rect{laneL, L.party.y, std::max(0.0f, L.party.x - (slots > 0 ? t.S(t.laneGapRight) : G) - laneL), L.party.h};
        L.dock.w    = std::max(0.0f, L.partyFrame.x - G - L.dock.x);
        L.equip.x   = L.dock.x + L.dock.w - P - eqW;
        L.dps.w     = std::max(L.dps.w, L.equip.x - G - L.dps.x);
        L.inventory.w = L.dps.w;
        return L;
    }

    // Every setup that changes the sums: common screens, icon slots, dock heights, a theme's tiles, and both docks.
    template <typename Each>
    void Setups(Each&& each)
    {
        constexpr float screens[][2] = {{1920, 1080}, {2560, 1440}, {3840, 2160}, {3440, 1440}, {1920, 1200}, {1680, 1050}, {1366, 768}, {1280, 1024}};
        for (const auto& screen : screens)
            for (const float dockH : {235.0f, 196.0f, 300.0f})
                for (const float tiles : {0.0f, 14.0f})
                    for (const int slots : {0, 8, 16})
                        for (const int rows : {0, 1, 6}) // 0: the party in the dock
                            for (const float ui : {0.75f, 1.0f, 1.25f, 1.5f})
                            {
                                Theme t;
                                t.scale = screen[1] / 1080.0f, t.dockH = dockH, t.tileRoom = tiles;
                                Ask a;
                                a.screenW = screen[0], a.screenH = screen[1], a.ui = ui, a.slots = slots;
                                a.framed = rows > 0, a.rows = std::max(1, rows);
                                char name[96];
                                std::snprintf(name, sizeof name, "%.0fx%.0f dock %.0f+%.0f slots %d rows %d ui %.2f", a.screenW, a.screenH, dockH, tiles, slots, rows, ui);
                                each(a, t, std::string(name));
                            }
    }

    auto Scale(const Scales& s, int i) -> float { return i == 0 ? s.minimap : i == 1 ? s.dps : i == 2 ? s.party : s.gear; }
} // namespace

int main()
{
    // The Panels layout's frames and the bars over them, by ComputeEmberLayout's and PlaceTopPills' sums: no frame reaches the
    // bars, whatever the theme lays along its top. {tileRoom, the band's height}: none, Whitegate and Winter, a picture.
    for (const auto& [room, bandH] : {std::pair{0.0f, 0.0f}, {16.0f, 18.0f}, {40.0f, 44.0f}})
        Setups([room = room, bandH = bandH](const Ask& a, Theme t, const std::string& name) {
            t.tileRoom       = room;
            const auto L     = dockarrange::Place<Rect>(a, t);
            const float inset = std::floor(t.S(6)), k = t.scale;
            const float band = bandH > 0 ? std::round(3 * k) + std::round(bandH * k) + std::max(1.0f, std::floor(k)) + t.S(2) - inset : 0.0f;
            const float top  = std::min({L.chat.y, L.party.y, L.equip.y, L.minimap.y}) - inset - std::max(L.tileRoom, band);
            const float bars = std::floor(L.dock.y - (61 + 46 * (a.ui - 1)) * k) + std::floor(46 * k * a.ui);
            Check(a.framed || bars < top, "the bars clear the panels: " + name);
        });

    // Without room for the theme's art, the dock is as it is in a theme that has none.
    Setups([](Ask a, Theme t, const std::string& name) {
        a.artRoom     = false;
        const auto is = dockarrange::Place<Rect>(a, t);
        t.tileRoom    = 0;
        const auto plain = dockarrange::Place<Rect>(a, t);
        Check(is.tileRoom == 0.0f && is.dock.y == plain.dock.y && is.dock.h == plain.dock.h && is.chat.y == plain.chat.y && is.chat.h == plain.chat.h,
            "no room left for art: " + name);
    });

    // Nobody's dock moves for this: at scale 1 it is as it was, whatever the setup.
    Setups([](const Ask& a, const Theme& t, const std::string& name) {
        const auto was = Before(a, t);
        const auto is  = dockarrange::Place<Rect>(a, t);
        // Up to 3.40, a framed party at small scales on narrow screens could leave the DPS meter under the equipment.
        const bool crossed = a.framed && Right(was.dps) > was.equip.x - t.S(t.gap) + 0.5f;
        Check(Same(was.dock, is.dock) && Same(was.chat, is.chat) && Same(was.minimap, is.minimap) && Same(was.equip, is.equip) &&
                  Same(was.party, is.party) && Same(was.buffLane, is.buffLane) && Same(was.partyFrame, is.partyFrame),
            "as before: " + name);
        Check(crossed || (Same(was.dps, is.dps) && Same(was.inventory, is.inventory)), "the DPS meter as before: " + name);
    });

    // Testah's screen, 3.40: the places in their session file are these, in 1080p px.
    {
        Theme t;
        t.scale = 1440.0f / 1080.0f;
        Ask a;
        a.screenW = 2560, a.screenH = 1440, a.slots = 8, a.framed = true;
        const auto L = dockarrange::Place<Rect>(a, t);
        const auto logical = [&](const Rect& r) { return Rect{std::round(r.x / t.scale), std::round(r.y / t.scale), std::round(r.w / t.scale), std::round(r.h / t.scale)}; };
        Check(Same(logical(L.chat), Rect{22, 857, 653, 201}) && Same(logical(L.minimap), Rect{691, 857, 201, 201}) &&
                  Same(logical(L.dps), Rect{908, 857, 214, 201}) && Same(logical(L.party), Rect{1542, 1023, 356, 38}, 1.1f),
            "the dock on a 1440p screen");
    }

    // Every mix of scales in every setup: side by side, in the dock, on the screen.
    Setups([](const Ask& ask, const Theme& t, const std::string& setup) {
        const auto plain = dockarrange::Place<Rect>(ask, t);
        // A screen too narrow for the dock at scale 1 is no worse off for a scale, and the rest isn't checked there.
        const bool roomy = dockarrange::Sizes<Theme>(t, ask).Fits(plain.ui, Scales{});
        constexpr float mixes[][4] = {{1.25f, 1, 1, 1}, {1, 1.25f, 1, 1}, {1, 1, 1.25f, 1}, {1, 1, 1, 1.25f}, {1.5f, 1.5f, 1.5f, 1.5f}, {0.75f, 0.75f, 0.75f, 0.75f},
            {1.5f, 0.75f, 1, 1.2f}, {1, 1, 1.5f, 0.75f}};
        for (const auto& mix : mixes)
        {
            Ask a    = ask;
            a.scales = Scales{mix[0], mix[1], mix[2], mix[3]};
            const auto L = dockarrange::Place<Rect>(a, t);
            char tail[64];
            std::snprintf(tail, sizeof tail, " map %.2f dps %.2f party %.2f gear %.2f", mix[0], mix[1], mix[2], mix[3]);
            const std::string name = setup + tail;
            for (int i = 0; i < 4; ++i)
                Check(Scale(L.scales, i) <= mix[i] + 0.001f && Scale(L.scales, i) >= std::min(1.0f, mix[i]) - 0.001f, "a scale only comes down, to 1 at the least: " + name);
            Check(std::fabs(Bottom(L.dock) - Bottom(plain.dock)) < 0.02f && L.dock.y <= plain.dock.y + 0.02f, "the dock grows upward: " + name);
            if (!roomy)
                continue;
            const float G = t.S(t.gap) - 0.5f, P = t.S(t.padding) - 0.5f;
            Check(L.dock.y >= a.screenH * 0.4f - L.tileRoom - 0.5f, "no more than its part of the screen: " + name);
            Check(L.chat.w >= t.S(dockarrange::kChatMin) - 0.5f, "the chat keeps its least width: " + name);
            Check(Right(L.chat) + G <= L.minimap.x && Right(L.minimap) + G <= L.dps.x, "chat, map and DPS side by side: " + name);
            Check(Right(L.dps) + G <= (a.framed ? L.equip.x : L.party.x), "then the equipment or the party: " + name);
            Check(a.framed || Right(L.party) + G <= L.equip.x, "and the party before the equipment: " + name);
            Check(Right(L.equip) + P <= Right(L.dock), "the equipment in the dock: " + name);
            Check(!a.framed || (Right(L.dock) + G <= L.partyFrame.x && Right(L.partyFrame) <= a.screenW), "the party's frame beside it: " + name);
            Check(L.buffLane.x + L.buffLane.w <= L.party.x && L.buffLane.w >= 0, "the icons before the party: " + name);
            for (const Rect* r : {&L.chat, &L.minimap, &L.dps, &L.equip, a.framed ? &L.chat : &L.party})
                Check(r->y >= L.dock.y + L.tileRoom + P && Bottom(*r) + P <= Bottom(L.dock), "each within the dock's height: " + name);
        }
    });

    // What the player sees for a scale there is room for.
    {
        Theme t;
        Ask a;
        a.screenW = 1920, a.screenH = 1080, a.slots = 8, a.framed = true;
        const auto plain = dockarrange::Place<Rect>(a, t);
        a.scales.minimap = 1.25f;
        const auto map = dockarrange::Place<Rect>(a, t);
        Check(std::fabs(map.minimap.w - plain.minimap.w * 1.25f) < 0.02f && std::fabs(map.minimap.h - map.minimap.w) < 0.02f, "a map at 1.25 is that much larger, and square");
        Check(map.dock.y < plain.dock.y - 40 && map.chat.w < plain.chat.w - 40, "the dock is taller for it and the chat narrower");
        Check(std::fabs(map.chat.h - map.minimap.h) < 0.02f, "the chat is as tall as the dock now");
        Check(std::fabs(map.equip.h - plain.equip.h) < 0.02f && std::fabs(Bottom(map.equip) - Bottom(plain.equip)) < 0.02f, "the equipment as large as before, on the dock's floor");
        a.scales = Scales{1.5f, 1.5f, 1.5f, 1.5f};
        const auto all = dockarrange::Place<Rect>(a, t);
        Check(all.scales.minimap < 1.5f && all.scales.minimap > 1.0f, "all of them at 1.5 come down to what fits");
        a.scales = Scales{0.75f, 1, 1, 1};
        const auto small = dockarrange::Place<Rect>(a, t);
        Check(std::fabs(small.dock.y - plain.dock.y) < 0.02f && small.chat.w > plain.chat.w + 40, "a smaller map leaves its room to the chat");
    }

    if (failures == 0)
        std::printf("dock arrange: ok\n");
    else
        std::fprintf(stderr, "%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
