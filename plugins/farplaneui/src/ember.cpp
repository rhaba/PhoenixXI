/**
 * Farplane UI - Ember Dock theme helpers (see ember.hpp).
 */
#include "ember.hpp"
#include "dockgeometry.hpp"
#include "tileband.hpp"
#include "ember_style.h"
#include "cfgui.hpp"
#include "readable.hpp"
#include "theme_colours.hpp"

#include <algorithm>
#include <string>

namespace farplaneui::ember
{
    auto T(void) -> Theme&
    {
        static Theme theme;
        return theme;
    }
    auto On(void) -> bool&
    {
        static bool on = true;
        return on;
    }
    auto ShowPainting(void) -> bool&
    {
        static bool on = true;
        return on;
    }
    auto ShowMapRing(void) -> bool&
    {
        static bool on = true;
        return on;
    }

    namespace
    {
        DockTheme g_dockTheme   = DockTheme::Ember;
        DockLayout g_dockLayout = DockLayout::Ember;

        // Whitegate's turquoise, darkened until its text reads on it.
        constexpr ImU32 kWhitegateSelected = style::RGBA(0x10, 0x74, 0x6D);
        // Phoenix Winter's ice, darkened likewise.
        constexpr ImU32 kWinterSelected = style::RGBA(0x1F, 0x6F, 0x96);

        // The Farplane themes': the flowers' orange and the lake's teal, darkened until ivory reads on them.
        constexpr ImU32 kFlowerFieldSelected = style::RGBA(0x9C, 0x4E, 0x0E);
        constexpr ImU32 kMoonlitLakeSelected = style::RGBA(0x1F, 0x6B, 0x66);
        // Their HP bars at half and when low, dark enough for the ivory number.
        constexpr ImU32 kFarplaneHpMid = style::RGBA(0x8F, 0x58, 0x10), kFarplaneHpLow = style::RGBA(0xB8, 0x3C, 0x28);

        // Its tiles are above the title, so the rows start lower than in Theme's own frame.
        constexpr PartyFrameSize kWhitegateParty{380, 38, 50, 10};
        // The Farplane themes' moon over the lake stands above the title.
        constexpr float kFarplanePartyArt = 104;
        constexpr PartyFrameSize kFarplaneParty{380, 38, 136, 10};
        // The dock gives the party's room to the frame, and the DPS meter takes the rest: never less than its own width.
        constexpr auto FitsDock(const PartyFrameSize& f) -> bool { return f.w + Theme{}.gap <= Theme{}.partyW; }
        static_assert(FitsDock(Theme{}.partyFrame) && FitsDock(modern::partyFrame) && FitsDock(kWhitegateParty) && FitsDock(kFarplaneParty));

        // Theme's own colours, which the palette has no slot for. Ember's are Theme's defaults.
        void OwnColours(DockTheme theme, Theme& t)
        {
            const Theme ember;
            t.amber = ember.amber, t.timestamp = ember.timestamp, t.tabIdle = ember.tabIdle, t.faintTrack = ember.faintTrack;
            t.rowSep = ember.rowSep, t.debuffFill = ember.debuffFill, t.debuffEdge = ember.debuffEdge, t.buffFill = ember.buffFill;
            t.buffEdge = ember.buffEdge, t.expireGlow = ember.expireGlow, t.overflowFill = ember.overflowFill;
            t.overflowEdge = ember.overflowEdge, t.overflowText = ember.overflowText;
            t.emberText = t.ember, t.selected = t.ember, t.corner = ember.corner, t.plainCards = ember.plainCards, t.roundMap = ember.roundMap;
            t.hpMarks = ember.hpMarks, t.hpColours = ember.hpColours, t.pillPanels = ember.pillPanels, t.partyFrame = ember.partyFrame;
            t.mockupRows = ember.mockupRows, t.tileBand = ember.tileBand, t.tileRoom = ember.tileRoom, t.bandLine = ember.bandLine;
            t.bandAspect = ember.bandAspect, t.partyArt = ember.partyArt, t.light = ember.light, t.accentInk = ember.accentInk;
            t.progress = t.ember, t.hpMid = ember.hpMid, t.hpLow = ember.hpLow;
            t.painting = ember.painting, t.partyScene = ember.partyScene, t.spark = ember.spark;
            if (theme == DockTheme::Metalworks)
            {
                t.amber = Hex(0xc3c9caff), t.timestamp = Hex(0xbcc1bfff), t.tabIdle = Hex(0x1b1e1ff2), t.rowSep = Hex(0xc3c9ca14);
                t.buffFill = Hex(0x1b1e1fe6), t.buffEdge = Hex(0x8b92943c);
                t.overflowFill = Hex(0xa8402be6), t.overflowEdge = Hex(0xf0a08aff), t.overflowText = Hex(0xf0eee6ff);
                t.emberText = FromU32(style::kMetalworksPalette.emberHot);
                t.corner = 0.0f, t.plainCards = true, t.roundMap = true;
                t.hpMarks = true, t.hpColours = true, t.pillPanels = true;
            }
            if (theme == DockTheme::Whitegate)
            {
                t.edge = Hex(0x1b9a90ff), t.edgeDim = Hex(0x13847cb0), t.selected = FromU32(kWhitegateSelected);
                t.amber = Hex(0xffcf6bff), t.timestamp = Hex(0xcbb8ccff), t.tabIdle = Hex(0x180b1ff2), t.rowSep = Hex(0xf3e8d214);
                t.buffFill = Hex(0x180b1fe6), t.buffEdge = Hex(0x13847c90);
                t.overflowFill = Hex(0xe9a52be6), t.overflowEdge = Hex(0xffcf6bff), t.overflowText = Hex(0x2a1633ff);
                t.corner = 0.4f, t.plainCards = true, t.hpColours = true, t.pillPanels = true, t.partyFrame = kWhitegateParty;
                t.tileBand = 18, t.tileRoom = 16; // less than the band: the dock's padding holds the rest
            }
            if (theme == DockTheme::Winter)
            {
                t.edge = Hex(0x5cbde9ff), t.edgeDim = Hex(0x5cbde9b0), t.selected = FromU32(kWinterSelected);
                t.amber = Hex(0xd4e2ecff), t.timestamp = Hex(0xa3bccfff), t.tabIdle = Hex(0x0b1520f2), t.rowSep = Hex(0xeef6fb14);
                t.buffFill = Hex(0x0b1520e6), t.buffEdge = Hex(0x5cbde960);
                t.overflowFill = Hex(0x5cbde9e6), t.overflowEdge = Hex(0xa9e1f8ff), t.overflowText = Hex(0x0b1520ff);
                t.plainCards = true;
                t.tileBand = 18, t.tileRoom = 16, t.bandLine = false; // icicles, in Whitegate's band
            }
            if (theme == DockTheme::FlowerField || theme == DockTheme::MoonlitLake)
            {
                t.amber = Hex(0xffc56bff), t.timestamp = Hex(0xb5adbbff), t.tabIdle = Hex(0x0b1020f2), t.rowSep = Hex(0xf6ead214);
                t.buffFill = Hex(0x060a16e6);
                t.plainCards = true, t.pillPanels = true, t.accentInk = true, t.spark = true;
                t.hpMarks = true, t.hpColours = true, t.hpMid = FromU32(kFarplaneHpMid), t.hpLow = FromU32(kFarplaneHpLow);
                t.roundMap = ShowMapRing();
                if (ShowPainting())
                {
                    t.painting = t.partyScene = true;
                    t.tileRoom = 14; // the dock's contents start under the thread of light
                    t.partyFrame = kFarplaneParty, t.partyArt = kFarplanePartyArt;
                }
            }
            if (theme == DockTheme::FlowerField)
            {
                t.edge = Hex(0xffc56bd9), t.edgeDim = Hex(0xffc56b66), t.selected = FromU32(kFlowerFieldSelected), t.buffEdge = Hex(0xffc56b60);
                // The accent is the colour of an HP warning, so what only fills up is gold.
                t.progress = t.amber;
                t.overflowFill = Hex(0xffa040e6), t.overflowEdge = Hex(0xffe0acff), t.overflowText = Hex(0x1a0d04ff);
            }
            if (theme == DockTheme::MoonlitLake)
            {
                t.edge = Hex(0x7fd6d0d9), t.edgeDim = Hex(0x7fd6d066), t.selected = FromU32(kMoonlitLakeSelected), t.buffEdge = Hex(0x7fd6d060);
                t.overflowFill = Hex(0x7fd6d0e6), t.overflowEdge = Hex(0xc9f3efff), t.overflowText = Hex(0x06201fff);
            }
            if (theme != DockTheme::Modern)
                return;
            t.partyFrame = modern::partyFrame, t.mockupRows = true;
            t.amber = Hex(0xd6cfb6ff), t.timestamp = Hex(0x8fb6d6ff), t.tabIdle = Hex(0x1c2840b4), t.rowSep = Hex(0xa9b8d012);
            t.buffFill = Hex(0x0a1426e6), t.buffEdge = Hex(0x9fb4d03c), t.expireGlow = Hex(0x7fc4ff96);
            t.overflowFill = Hex(0x3d7fb0e6), t.overflowEdge = Hex(0xaea690ff), t.overflowText = Hex(0x08101cff);
        }

        auto WithA(Rgba c, uint8_t a) -> Rgba
        {
            c.a = static_cast<float>(a) / 255.0f;
            return c;
        }
    } // namespace

    auto CurrentDockLayout(void) -> DockLayout
    {
        return g_dockLayout;
    }
    void UseDockLayout(DockLayout layout)
    {
        g_dockLayout = layout;
    }
    auto CurrentDockTheme(void) -> DockTheme
    {
        return g_dockTheme;
    }
    auto FromU32(ImU32 c) -> Rgba
    {
        return Rgba{static_cast<float>((c >> IM_COL32_R_SHIFT) & 0xFF) / 255.0f, static_cast<float>((c >> IM_COL32_G_SHIFT) & 0xFF) / 255.0f,
            static_cast<float>((c >> IM_COL32_B_SHIFT) & 0xFF) / 255.0f, static_cast<float>((c >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f};
    }

    namespace
    {
        // Each dock theme's colours, in DockTheme's order.
        constexpr const style::Palette* kPresets[] = {&style::kEmberPalette, &style::kModernPalette, &style::kMetalworksPalette, &style::kWhitegatePalette,
            &style::kWinterPalette, &style::kFlowerFieldPalette, &style::kMoonlitLakePalette};
        static_assert(std::size(kPresets) == kDockThemes, "a dock theme has no palette");
        auto Preset(DockTheme theme) -> const style::Palette&
        {
            return *kPresets[static_cast<size_t>(theme)];
        }
        // "/fpui theme <name>" takes a dock theme or a mask palette, so no name may be both.
        constexpr auto NamesApart(void) -> bool
        {
            for (const DockThemeInfo& dock : kDockThemeInfo)
                for (const auto& mask : kThemes)
                    if (SameThemeName(dock.name, mask.name) || SameThemeName(dock.label, mask.name))
                        return false;
            return true;
        }
        static_assert(NamesApart(), "a dock theme and a mask palette share a name");
        // WCAG contrast of two opaque colours.
        constexpr auto Luminance(ImU32 c) -> float
        {
            const auto channel = [c](int shift) { return static_cast<float>((c >> shift) & 0xFF) / 255.0f; };
            return readable::Luminance(channel(IM_COL32_R_SHIFT), channel(IM_COL32_G_SHIFT), channel(IM_COL32_B_SHIFT));
        }
        constexpr auto Contrast(ImU32 a, ImU32 b) -> float { return readable::Contrast(Luminance(a), Luminance(b)); }
        // Metalworks' panel is lighter than the glass themes', so its text is checked on the panel's lightest steel.
        constexpr const style::Palette& kSteel = style::kMetalworksPalette;
        static_assert(Contrast(kSteel.ivory, kSteel.glassTop) >= 4.5f && Contrast(kSteel.muted, kSteel.glassTop) >= 4.5f &&
                      Contrast(kSteel.dim, kSteel.glassTop) >= 4.5f && Contrast(kSteel.emberHot, kSteel.glassTop) >= 4.5f);
        static_assert(Contrast(kSteel.onEmber, kSteel.ember) >= 4.5f);
        constexpr const style::Palette& kLacquer = style::kWhitegatePalette;
        static_assert(Contrast(kLacquer.ivory, kLacquer.glassTop) >= 4.5f && Contrast(kLacquer.muted, kLacquer.glassTop) >= 4.5f &&
                      Contrast(kLacquer.dim, kLacquer.glassTop) >= 4.5f && Contrast(kLacquer.ember, kLacquer.glassTop) >= 4.5f &&
                      Contrast(kLacquer.danger, kLacquer.glassTop) >= 4.5f);
        constexpr const style::Palette& kFrost = style::kWinterPalette;
        static_assert(Contrast(kFrost.ivory, kFrost.glassTop) >= 4.5f && Contrast(kFrost.muted, kFrost.glassTop) >= 4.5f &&
                      Contrast(kFrost.dim, kFrost.glassTop) >= 4.5f && Contrast(kFrost.ember, kFrost.glassTop) >= 4.5f &&
                      Contrast(kFrost.danger, kFrost.glassTop) >= 4.5f);
        static_assert(Contrast(kFrost.ember, kFrost.onEmber) >= 4.5f && Contrast(kFrost.ivory, kWinterSelected) >= 4.5f);
        static_assert(Contrast(kLacquer.ember, kLacquer.onEmber) >= 4.5f && Contrast(kLacquer.ivory, kWhitegateSelected) >= 4.5f);
        // The darkest ground a light theme's text is drawn on. No theme here is light now; the next one sets its own.
        constexpr ImU32 kFold = style::RGBA(0xF1, 0xDD, 0xC3);
        // The Farplane themes share all but their accents.
        constexpr const style::Palette& kDay = style::kFlowerFieldPalette;
        constexpr const style::Palette& kMoon = style::kMoonlitLakePalette;
        static_assert(Contrast(kDay.ivory, kDay.glassTop) >= 4.5f && Contrast(kDay.muted, kDay.glassTop) >= 4.5f && Contrast(kDay.dim, kDay.glassTop) >= 4.5f &&
                      Contrast(kDay.danger, kDay.glassTop) >= 4.5f && Contrast(kDay.ember, kDay.glassTop) >= 4.5f && Contrast(kMoon.ember, kMoon.glassTop) >= 4.5f);
        static_assert(Contrast(kDay.onEmber, kDay.ember) >= 4.5f && Contrast(kMoon.onEmber, kMoon.ember) >= 4.5f);
        static_assert(Contrast(kDay.ivory, kFlowerFieldSelected) >= 4.5f && Contrast(kMoon.ivory, kMoonlitLakeSelected) >= 4.5f);
        static_assert(Contrast(kDay.ivory, kDay.hp) >= 4.5f && Contrast(kDay.ivory, kFarplaneHpMid) >= 4.5f &&
                      Contrast(kDay.ivory, kFarplaneHpLow) >= 4.5f);
        static_assert(Contrast(style::RGBA(0xFF, 0xFF, 0xFF), kLacquer.hp) >= 4.5f); // the HP number, on its bar
        auto ToU32(const Rgba& c) -> ImU32
        {
            const auto ch = [](float v) { return static_cast<unsigned>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
            return IM_COL32(ch(c.r), ch(c.g), ch(c.b), ch(c.a));
        }
    } // namespace

    auto TextSetting(DockTheme theme, TextRole role) -> ColourSetting&
    {
        static ColourSetting settings[kDockThemes][kTextRoles]{};
        return settings[static_cast<int>(theme) % kDockThemes][static_cast<int>(role) % kTextRoles];
    }
    auto TextDefault(DockTheme theme, TextRole role) -> Rgba
    {
        const style::Palette& p = Preset(theme);
        return FromU32(role == TextRole::Text ? p.ivory : role == TextRole::Secondary ? p.muted : p.dim);
    }
    auto TextRoleName(TextRole role) -> const char*
    {
        return role == TextRole::Text ? "text" : role == TextRole::Secondary ? "secondary" : "hint";
    }

    void UseDockTheme(DockTheme theme)
    {
        style::gPalette = Preset(theme);
        // The player's text colours for this theme, over the preset's.
        ImU32* const text[kTextRoles] = {&style::gPalette.ivory, &style::gPalette.muted, &style::gPalette.dim};
        for (int r = 0; r < kTextRoles; ++r)
            if (const ColourSetting& s = TextSetting(theme, static_cast<TextRole>(r)); s.custom)
                *text[r] = ToU32(Rgba{s.colour.r, s.colour.g, s.colour.b, 1.0f});
        g_dockTheme     = theme;
        style::UseFaces(theme);
        // The colours T() shares with the palette come from it (one place for each value); the rest are T()'s own.
        const style::Palette& p = style::gPalette;
        Theme& t = T();
        t.glass = FromU32(p.glass), t.glassDeep = FromU32(p.glassDeep), t.track = FromU32(p.track);
        t.edge = WithA(FromU32(p.alloy[3]), 0xd9), t.edgeDim = WithA(FromU32(p.alloy[2]), 0x80);
        t.ember = FromU32(p.ember), t.emberLow = FromU32(p.emberLow);
        t.ivory = FromU32(p.ivory), t.muted = FromU32(p.muted), t.dim = FromU32(p.dim);
        t.mp = FromU32(p.aether), t.ok = FromU32(p.vigor), t.bad = FromU32(p.danger);
        OwnColours(theme, t);
    }

    auto Themed(uint32_t rgba) -> Rgba
    {
        return Hex(ThemeColour(g_dockTheme, rgba));
    }

    namespace
    {
        int g_overWorld = 0; // OverWorlds alive
    } // namespace
    OverWorld::OverWorld(void) { ++g_overWorld; }
    OverWorld::~OverWorld(void) { --g_overWorld; }
    auto WorldIvory(void) -> Rgba
    {
        return Light() ? FromU32(style::kEmberPalette.ivory) : T().ivory;
    }
    auto Light(void) -> bool
    {
        return On() && T().light;
    }
    auto Readable(const Rgba& c) -> Rgba
    {
        if (!Light() || g_overWorld > 0)
            return c;
        const Rgba onAccent = FromU32(style::kOnEmber);
        if (c.r == onAccent.r && c.g == onAccent.g && c.b == onAccent.b)
            return c;
        return readable::Darken(c, Luminance(kFold));
    }
    auto Ink(const Rgba& c) -> ImVec4
    {
        return ToVec4(Readable(c));
    }
    auto Ink(const ImVec4& c) -> ImVec4
    {
        return Ink(Rgba{c.x, c.y, c.z, c.w});
    }
    auto OnAccent(void) -> Rgba
    {
        return T().accentInk ? FromU32(style::kOnEmber) : T().ivory;
    }
    auto TextShadow(void) -> Rgba
    {
        if (!Light())
            return Rgba{0, 0, 0, 210.0f / 255.0f};
        Rgba halo = FromU32(style::kOnEmber); // the paper, which Readable leaves alone
        halo.a    = 0.55f;
        return halo;
    }

    auto Tex(Context& ctx, const char* name, UINT* w, UINT* h) -> IDirect3DTexture8*
    {
        if (ctx.textures == nullptr)
            return nullptr;
        return ctx.textures->Under(ctx.resourceDir, "ember_dock\\", name, w, h); // every frame: no path built on a hit
    }

    namespace
    {
        // Horizontal 3-slice: caps keep the texture's round ends (texture cap = half its height).
        void Slice3(host::Gui* gui, IDirect3DTexture8* tex, UINT tw, UINT th, const ImVec2& pos, const ImVec2& size, const Rgba& tint, float alpha)
        {
            const float cap  = std::min(size.y * 0.5f, size.x * 0.5f);
            const float ucap = static_cast<float>(th) * 0.5f / static_cast<float>(std::max<UINT>(1, tw));
            ui::ImageAt(gui, tex, pos, ImVec2(cap, size.y), ImVec2(0, 0), ImVec2(ucap, 1), tint, alpha);
            if (size.x > cap * 2)
                ui::ImageAt(gui, tex, ImVec2(pos.x + cap, pos.y), ImVec2(size.x - cap * 2, size.y), ImVec2(ucap, 0), ImVec2(1 - ucap, 1), tint, alpha);
            ui::ImageAt(gui, tex, ImVec2(pos.x + size.x - cap, pos.y), ImVec2(cap, size.y), ImVec2(1 - ucap, 0), ImVec2(1, 1), tint, alpha);
        }
        void Flat(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, const Rgba& c, float alpha)
        {
            if (ctx.white != nullptr)
                ui::ImageAt(gui, ctx.white, pos, size, ImVec2(0, 0), ImVec2(1, 1), c, alpha);
        }
    } // namespace

    void Glass(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float alpha, bool card)
    {
        if (card && T().plainCards)
        {
            Rgba fill = T().glassDeep, edge = T().edgeDim;
            fill.a *= alpha, edge.a *= alpha;
            RoundRect(gui, pos, size, fill, edge, T().S(T().radius), 1.0f);
            return;
        }
        UINT tw = 0, th = 0;
        if (IDirect3DTexture8* t = Tex(ctx, "glass_panel_9slice", &tw, &th); t != nullptr)
            ui::NineSlice(gui, t, tw, th, pos, size, 11.0f, std::min(T().S(11), std::min(size.x, size.y) * 0.5f), Rgba{1, 1, 1, 1}, alpha);
        else
            Flat(ctx, gui, pos, size, T().glass, alpha);
    }
    namespace
    {
        // The panel a band is for: the dock and the chat's panel carry the theme's wordmark, the party's its figures.
        enum class BandOn : uint8_t { Other, Dock, Party, PartyFrame };
        auto BandHeight(BandOn on) -> float { return on == BandOn::PartyFrame && T().partyArt > 0 ? T().partyArt : T().tileBand; }

        const Rgba kAsDrawn{1, 1, 1, 1};

        // The moon over the lake along the top of panel r, `h` tall: the middle of a wide picture.
        template <class Emit>
        void PartyScene(Context& ctx, const Rect& r, float h, Emit&& emit)
        {
            IDirect3DTexture8* art = h >= 1.0f ? Tex(ctx, "party_art") : nullptr;
            const float edge = std::max(1.0f, std::floor(T().scale)), w = r.w - 2 * edge;
            if (art == nullptr || w <= 0)
                return;
            const float half = std::min(0.5f, 0.5f * w / (h * tileband::kPartyAspect));
            emit(SpriteQuad{art, r.x + edge, r.y + edge, w, h, 0.5f - half, 0, 0.5f + half, 1, kAsDrawn});
        }

        // The same picture in r, along the bottom of the party's panel: its top fades in, and a lower r shows less of the sky.
        template <class Emit>
        void PartySceneUnder(Context& ctx, const Rect& r, Emit&& emit)
        {
            IDirect3DTexture8* art = r.w > 0 && r.h > 0 ? Tex(ctx, "party_art") : nullptr;
            if (art == nullptr)
                return;
            constexpr float kEnd = 0.85f; // the lake, before the picture has melted away
            const float whole = T().S(T().partyArt) / kEnd, half = std::min(0.5f, 0.5f * r.w / (whole * tileband::kPartyAspect));
            const float y0 = std::floor(r.y), y1 = std::floor(r.y + r.h), step = std::max(1.0f, std::round(T().S(2)));
            constexpr int kSteps = 14;
            const auto strip = [&](float a, float b, float alpha) {
                const auto v = [&](float y) { return kEnd - (y1 - y) / whole; };
                emit(SpriteQuad{art, r.x, a, r.w, b - a, 0.5f - half, std::max(0.0f, v(a)), 0.5f + half, v(b), Rgba{1, 1, 1, alpha}});
            };
            for (int i = 0; i < kSteps; ++i)
                strip(y0 + static_cast<float>(i) * step, y0 + static_cast<float>(i + 1) * step, (static_cast<float>(i) + 0.5f) / kSteps);
            strip(y0 + kSteps * step, y1, 1.0f);
        }

        // The landscape that rises out of the top of `dock`, its ends faded out, and the emblem on it.
        template <class Emit>
        void DockPainting(Context& ctx, const Rect& dock, Emit&& emit)
        {
            const Theme& t = T();
            IDirect3DTexture8* art = Tex(ctx, "dock_painting");
            const float above = std::round(t.S(tileband::kPaintingAbove)), h = above + std::round(t.S(tileband::kPaintingInside));
            if (art == nullptr || dock.w < 2 * above)
                return;
            constexpr int kSteps = 12;
            const float x0 = std::round(dock.x), x1 = std::round(dock.x + dock.w), y = std::round(dock.y) - above;
            const float step = std::max(1.0f, std::round(t.S(4))), fade = step * kSteps;
            // Each strip is a window on the same picture, so they meet without seams.
            const auto strip = [&](float a, float b, float alpha) {
                tileband::Mirrored(x0, x1, std::round(h * tileband::kPaintingAspect), [&](const tileband::Piece& p) {
                    const float from = std::max(a, p.x), to = std::min(b, p.x + p.w);
                    if (to <= from)
                        return;
                    const auto u = [&](float x) { return p.u0 + (p.u1 - p.u0) * (x - p.x) / p.w; };
                    emit(SpriteQuad{art, from, y, to - from, h, u(from), 0, u(to), 1, Rgba{1, 1, 1, alpha}});
                });
            };
            for (int i = 0; i < kSteps; ++i)
            {
                const float in = static_cast<float>(i) * step, alpha = (static_cast<float>(i) + 0.5f) / kSteps;
                strip(x0 + in, x0 + in + step, alpha);
                strip(x1 - in - step, x1 - in, alpha);
            }
            strip(x0 + fade, x1 - fade, 1.0f);
            // The emblem, clear of the compass and the bars that stand on the painting too, wherever the player has them.
            const Layout& L = ctx.layout;
            Rect ribbon     = ctx.compassRibbon;
            if (ribbon.w > 0)
                ribbon.w = std::max(ribbon.w, x1 - ribbon.x); // all of its line, or a short zone name would let the emblem drop
            const Rect taken[] = {ctx.compassRose, ribbon, L.targetbar, L.ticks, L.points};
            const Rect spot    = dockgeo::ClearSpot(Rect{x0 + t.S(14), y, x1 - x0 - 2 * t.S(14), above}, t.S(84), t.S(48), t.S(8), taken);
            if (IDirect3DTexture8* mark = spot.w > 0 ? Tex(ctx, "band_mark") : nullptr; mark != nullptr)
                emit(SpriteQuad{mark, std::floor(spot.x), std::floor(spot.y), std::floor(spot.w), std::floor(spot.h), 0, 0, 1, 1, kAsDrawn});
        }

        // The band of tiles on panel r as quads, for the dock's sprites and ImGui alike: emit(SpriteQuad) for each tile and
        // for the line under them. On whole pixels, so the tiles show no seams.
        template <class Emit>
        void BandQuads(Context& ctx, const Rect& r, float inset, float k, BandOn on, Emit&& emit)
        {
            const Theme& t = T();
            IDirect3DTexture8* tile = t.tileBand > 0 ? Tex(ctx, "band_tile") : nullptr;
            if (tile == nullptr)
                return;
            const float edge = std::round(inset * k), h = std::round(BandHeight(on) * k);
            const float x0 = std::round(r.x) + edge, x1 = std::round(r.x + r.w) - edge, y = std::round(r.y) + edge;
            if (x1 <= x0 || edge + h > r.h)
                return;
            const Rgba white{1, 1, 1, 1};
            const auto piece = [&](const tileband::Piece& p) { emit(SpriteQuad{tile, p.x, y, p.w, h, p.u0, 0, p.u1, 1, white}); };
            if (t.bandAspect <= 2.0f)
                tileband::Cover(x0, x1, h * 2, piece);
            else
            {
                // A picture lies still on the screen, so panels side by side show one landscape.
                tileband::Run(x0, x1, 0.0f, h * t.bandAspect, piece);
                // The figures end the party's panel at its right, twice as wide as tall; the wordmark starts the dock, eight times.
                if (on == BandOn::Party || on == BandOn::PartyFrame)
                {
                    if (IDirect3DTexture8* art = h * 2 <= x1 - x0 ? Tex(ctx, "party_art") : nullptr; art != nullptr)
                        emit(SpriteQuad{art, x1 - h * 2, y, h * 2, h, 0, 0, 1, 1, white});
                }
                else if (on == BandOn::Dock && h * 8 <= x1 - x0)
                    if (IDirect3DTexture8* mark = Tex(ctx, "band_mark"); mark != nullptr)
                        emit(SpriteQuad{mark, x0, y, h * 8, h, 0, 0, 1, 1, white});
            }
            if (ctx.white != nullptr && t.bandLine)
                emit(SpriteQuad{ctx.white, x0, y + h, x1 - x0, std::max(1.0f, std::floor(k)), 0, 0, 1, 1, t.ember});
        }
    } // namespace
    void TileBand(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float inset, float k)
    {
        BandQuads(ctx, Rect{pos.x, pos.y, size.x, size.y}, inset, k, BandOn::Other, [&](const SpriteQuad& q) {
            ui::ImageAt(gui, q.tex, ImVec2(q.x, q.y), ImVec2(q.w, q.h), ImVec2(q.u0, q.v0), ImVec2(q.u1, q.v1), q.color);
        });
    }
    auto TileBandBottom(float inset, float k, bool partyFrame) -> float
    {
        return BandHeight(partyFrame ? BandOn::PartyFrame : BandOn::Other) > 0 ? std::round(inset * k) + std::round(BandHeight(partyFrame ? BandOn::PartyFrame : BandOn::Other) * k) + std::max(1.0f, std::floor(k)) : 0.0f;
    }
    void Pill(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, const Rgba& tint, float alpha)
    {
        UINT tw = 0, th = 0;
        IDirect3DTexture8* t = Tex(ctx, size.y <= 8 ? "pill_fill_white_8" : "pill_fill_white_16", &tw, &th);
        if (t != nullptr)
            Slice3(gui, t, tw, th, pos, size, tint, alpha);
        else
            Flat(ctx, gui, pos, size, tint, alpha);
    }
    void Track(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float alpha)
    {
        UINT tw = 0, th = 0;
        if (IDirect3DTexture8* t = Tex(ctx, "pill_track_16", &tw, &th); t != nullptr)
            Slice3(gui, t, tw, th, pos, size, Rgba{1, 1, 1, 1}, alpha);
        else
            Flat(ctx, gui, pos, size, T().track, alpha);
    }
    void Bar(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float frac, const Rgba& fill, TrackKind track, float alpha)
    {
        // ImGui's own progress bar with full rounding: a clean vector pill at any size (the stretched
        // pill textures looked uneven on short, wide bars). Overlay "##" = no text.
        (void)ctx;
        frac = std::clamp(frac, 0.0f, 1.0f);
        if (size.x < 1 || size.y < 1)
            return;
        const Theme& t = T();
        auto a = [&](Rgba c) { c.a *= alpha; return ToVec4(c); };
        const Rgba trackCol = track == TrackKind::Dark ? t.track : track == TrackKind::Faint ? t.faintTrack : Rgba{0, 0, 0, 0};
        const ImVec2 keep   = gui->GetCursorScreenPos();
        gui->PushStyleVar(ImGuiStyleVar_FrameRounding, Corner(size.y * 0.5f));
        gui->PushStyleVar(ImGuiStyleVar_FrameBorderSize, track == TrackKind::Dark ? 1.0f : 0.0f);
        gui->PushStyleColor(ImGuiCol_FrameBg, a(trackCol));
        gui->PushStyleColor(ImGuiCol_Border, a(t.edgeDim));
        gui->PushStyleColor(ImGuiCol_PlotHistogram, a(fill));
        gui->SetCursorScreenPos(pos);
        gui->ProgressBar(frac, size, "##");
        gui->PopStyleColor(3);
        gui->PopStyleVar(2);
        gui->SetCursorScreenPos(keep);
    }
    namespace
    {
        // An ImGui frame with nothing in it, its radius as given.
        void Frame(host::Gui* gui, const ImVec2& pos, const ImVec2& size, const Rgba& fill, const Rgba& edge, float radius, float border)
        {
            if (size.x < 1 || size.y < 1)
                return;
            const ImVec2 keep = gui->GetCursorScreenPos();
            gui->PushStyleVar(ImGuiStyleVar_FrameRounding, radius);
            gui->PushStyleVar(ImGuiStyleVar_FrameBorderSize, border);
            gui->PushStyleColor(ImGuiCol_FrameBg, ToVec4(fill));
            gui->PushStyleColor(ImGuiCol_Border, ToVec4(edge));
            gui->SetCursorScreenPos(pos);
            gui->ProgressBar(0.0f, size, "##"); // frame only: fill + border, nothing inside
            gui->PopStyleColor(2);
            gui->PopStyleVar(2);
            gui->SetCursorScreenPos(keep);
        }
    } // namespace
    void RoundRect(host::Gui* gui, const ImVec2& pos, const ImVec2& size, const Rgba& fill, const Rgba& edge, float radius, float border)
    {
        Frame(gui, pos, size, fill, edge, Corner(radius), border);
    }
    void Disc(host::Gui* gui, const ImVec2& centre, float radius, const Rgba& fill)
    {
        Frame(gui, ImVec2(centre.x - radius, centre.y - radius), ImVec2(radius * 2.0f, radius * 2.0f), fill, Rgba{0, 0, 0, 0}, radius, 0.0f);
    }
    void Slot(Context& ctx, host::Gui* gui, const ImVec2& pos, float size, bool filled)
    {
        UINT tw = 0, th = 0;
        // Modern: the supplied cell (gold rim), filled or not; its 9-slice is 2m+1 wide, drawn at the mockup's scale.
        if (CurrentDockTheme() == DockTheme::Modern)
            if (IDirect3DTexture8* t = Tex(ctx, "slot_frame_9slice", &tw, &th); t != nullptr && tw > 2)
            {
                const float m = static_cast<float>((tw - 1) / 2);
                ui::NineSlice(gui, t, tw, th, pos, ImVec2(size, size), m, std::min(T().S(m * 1080.0f / 756.0f), size * 0.5f), Rgba{1, 1, 1, 1});
                return;
            }
        if (IDirect3DTexture8* t = Tex(ctx, filled ? "slot_filled" : "slot_empty", &tw, &th); t != nullptr)
            ui::NineSlice(gui, t, tw, th, pos, ImVec2(size, size), 9.0f, std::min(T().S(8), size * 0.5f), Rgba{1, 1, 1, 1});
        else
            Flat(ctx, gui, pos, ImVec2(size, size), T().glassDeep, 1.0f);
    }
    namespace
    {
        // Modern's frames are cut from the supplied mockup (tools/gen_modern_dock.py); a mockup pixel is this many
        // pixels at 1080p. Its 9-slices are 2m+1 wide, so the slice is read from the texture.
        constexpr float kMockup = 1080.0f / 756.0f;
        auto Modern(void) -> bool { return CurrentDockTheme() == DockTheme::Modern; }
        // The status bar texture (bar_frame.png): left cap | glass | gem | glass | right cap, in mockup pixels, and
        // its body (the bar without the gems' tips) rows.
        constexpr float kBarCap = 11, kBarFill = 2, kBarGem = 43, kBarW = 69, kBarTop = 4, kBarBody = 34, kBarH = 42;
        // The location ribbon (ribbon_frame.png): end scroll | glass | end scroll.
        constexpr float kRibbonCap = 16;
        // The gil pill (gil_pill.png): coin end | glass (2) | right end.
        constexpr float kGilCapL = 16, kGilCapR = 9;
        // The party tab (party_tab.png): end | glass (2) | end.
        constexpr float kTabCap = 16;
    } // namespace

    void RoundFrame(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size)
    {
        UINT tw = 0, th = 0;
        if (IDirect3DTexture8* t = Tex(ctx, "minimap_frame_9slice", &tw, &th); t != nullptr)
        {
            const float src = Modern() ? static_cast<float>((tw - 1) / 2) : 11.0f;
            const float dst = Modern() ? T().S(src * kMockup) : T().S(11);
            ui::NineSlice(gui, t, tw, th, pos, size, src, std::min(dst, std::min(size.x, size.y) * 0.5f), Rgba{1, 1, 1, 1});
        }
    }
    void Spark(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float frac)
    {
        IDirect3DTexture8* t = On() && T().spark && frac > 0.0f ? Tex(ctx, "spark") : nullptr;
        if (t == nullptr)
            return;
        const float d = std::floor(size.y * 3.0f), x = pos.x + size.x * std::min(frac, 1.0f);
        ui::ImageAt(gui, t, ImVec2(std::floor(x - d * 0.5f), std::floor(pos.y + (size.y - d) * 0.5f)), ImVec2(d, d), ImVec2(0, 0), ImVec2(1, 1), Rgba{1, 1, 1, 1});
    }
    auto MapPlate(Context& ctx, float side) -> IDirect3DTexture8*
    {
        if (!On() || !T().roundMap)
            return nullptr;
        // Drawn at 256 and 512 px: textures have no smaller copies, so one size would not shrink cleanly.
        return Tex(ctx, side > 256.0f ? "minimap_plate@2x" : "minimap_plate");
    }
    auto BarFrame(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size) -> bool
    {
        if (!Modern() || size.x < 1 || size.y < 1)
            return false;
        IDirect3DTexture8* t = Tex(ctx, "bar_frame");
        if (t == nullptr)
            return false;
        // The texture's body fills the bar; the gems' tips stand out above and below it.
        const float k = size.y / kBarBody, y = std::floor(pos.y - kBarTop * k), h = kBarH * k;
        const float cap = kBarCap * k, gem = size.x >= (kBarCap * 2 + kBarGem) * k ? kBarGem * k : 0.0f;
        const float u = 1.0f / kBarW;
        const float gx = std::floor(pos.x + (size.x - gem) * 0.5f), right = pos.x + size.x;
        const Rgba white{1, 1, 1, 1};
        gui->PushClipRect(ImVec2(0, 0), gui->GetIO().DisplaySize, false);
        auto piece = [&](float x0, float x1, float u0, float u1) {
            if (x1 > x0)
                ui::ImageAt(gui, t, ImVec2(x0, y), ImVec2(x1 - x0, h), ImVec2(u0, 0), ImVec2(u1, 1), white, 1.0f);
        };
        piece(pos.x, pos.x + cap, 0, kBarCap * u);
        const float fillU0 = (kBarCap + 0.5f) * u, fillU1 = (kBarCap + kBarFill - 0.5f) * u;
        if (gem > 0)
        {
            piece(pos.x + cap, gx, fillU0, fillU1);
            piece(gx, gx + gem, (kBarCap + kBarFill) * u, (kBarCap + kBarFill + kBarGem) * u);
            piece(gx + gem, right - cap, fillU0, fillU1);
        }
        else
            piece(pos.x + cap, right - cap, fillU0, fillU1);
        piece(right - cap, right, 1.0f - kBarCap * u, 1.0f);
        gui->PopClipRect();
        return true;
    }
    namespace
    {
        // A supplied three-piece strip (left end | glass | right end) over pos/size: the ends keep their shape at the
        // strip's height (srcL / srcR texels wide, no wider than maxL / maxR), the glass between them stretches.
        // Returns the right end's drawn width.
        auto ThreeSlice(host::Gui* gui, IDirect3DTexture8* t, UINT tw, UINT th, const ImVec2& pos, const ImVec2& size, float srcL, float srcR, float maxL,
            float maxR) -> float
        {
            const float k = size.y / static_cast<float>(th), u = 1.0f / static_cast<float>(tw);
            const float capL = std::min(srcL * k, maxL), capR = std::min(srcR * k, maxR);
            const Rgba white{1, 1, 1, 1};
            ui::ImageAt(gui, t, pos, ImVec2(capL, size.y), ImVec2(0, 0), ImVec2(srcL * u, 1), white, 1.0f);
            ui::ImageAt(gui, t, ImVec2(pos.x + capL, pos.y), ImVec2(size.x - capL - capR, size.y), ImVec2((srcL + 0.5f) * u, 0),
                ImVec2((static_cast<float>(tw) - srcR - 0.5f) * u, 1), white, 1.0f);
            ui::ImageAt(gui, t, ImVec2(pos.x + size.x - capR, pos.y), ImVec2(capR, size.y), ImVec2(1.0f - srcR * u, 0), ImVec2(1, 1), white, 1.0f);
            return capR;
        }
    } // namespace

    auto RibbonFrame(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size) -> bool
    {
        if (!Modern() || size.x < 1 || size.y < 1)
            return false;
        UINT tw = 0, th = 0;
        IDirect3DTexture8* t = Tex(ctx, "ribbon_frame", &tw, &th);
        if (t == nullptr || th == 0)
            return false;
        gui->PushClipRect(ImVec2(0, 0), gui->GetIO().DisplaySize, false);
        ThreeSlice(gui, t, tw, th, pos, size, kRibbonCap, kRibbonCap, size.x * 0.5f, size.x * 0.5f);
        gui->PopClipRect();
        return true;
    }
    auto GilPill(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size) -> float
    {
        if (!Modern() || size.x < 1 || size.y < 1)
            return 0.0f;
        UINT tw = 0, th = 0;
        IDirect3DTexture8* t = Tex(ctx, "gil_pill", &tw, &th);
        if (t == nullptr || th == 0 || tw <= kGilCapL + kGilCapR)
            return 0.0f;
        return ThreeSlice(gui, t, tw, th, pos, size, kGilCapL, kGilCapR, size.x * 0.5f, size.x * 0.25f);
    }
    auto PartyTab(Context& ctx, host::Gui* gui, float cx, float top, const char* text) -> bool
    {
        if (!Modern())
            return false;
        UINT tw = 0, th = 0;
        IDirect3DTexture8* t = Tex(ctx, "party_tab", &tw, &th);
        if (t == nullptr || th == 0 || tw <= 2 * kTabCap)
            return false;
        const float h = T().S(modern::tabH), cap = kTabCap * h / static_cast<float>(th);
        cfg::PushFont(gui, cfg::Font::SemiBold, std::floor(T().S(12)));
        const ImVec2 ts = gui->CalcTextSize(text);
        const float w = std::floor(ts.x + 2 * cap + T().S(4)), x = std::floor(cx - w * 0.5f);
        gui->PushClipRect(ImVec2(0, 0), gui->GetIO().DisplaySize, false);
        ThreeSlice(gui, t, tw, th, ImVec2(x, top), ImVec2(w, h), kTabCap, kTabCap, cap, cap);
        // The lettering sits in the tab's upper part (its lower rows are the frame's edge under it).
        TextCenter(gui, cx, std::floor(top + h * 0.40f - ts.y * 0.5f), T().ivory, text);
        gui->PopClipRect();
        cfg::PopFont(gui);
        return true;
    }
    auto CompassRose(Context& ctx, UINT* w, UINT* h) -> IDirect3DTexture8*
    {
        return Modern() ? Tex(ctx, "compass_rose", w, h) : nullptr;
    }
    void EdgeTab(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, bool left)
    {
        // Dock peek only. The baked tab is 20 px wide and the live tab is narrower, so stretch
        // the whole texture instead of nine-slicing (the centre column would collapse).
        const bool hi = ctx.layout.screenH / 1080.0f >= 1.5f;
        const char* name = left ? (hi ? "edge_tab_l@2x" : "edge_tab_l") : (hi ? "edge_tab_r@2x" : "edge_tab_r");
        IDirect3DTexture8* tex = ctx.textures != nullptr ? ctx.textures->Under(ctx.resourceDir, "ember_dock\\textures\\chrome\\", name) : nullptr;
        if (tex == nullptr && hi && ctx.textures != nullptr)
            tex = ctx.textures->Under(ctx.resourceDir, "ember_dock\\textures\\chrome\\", left ? "edge_tab_l" : "edge_tab_r");
        if (tex != nullptr)
        {
            ui::ImageAt(gui, tex, pos, size, ImVec2(0, 0), ImVec2(1, 1), Rgba{1, 1, 1, 1});
            return;
        }
        const Theme& t = T();
        RoundRect(gui, pos, size, t.glass, t.amber, size.x * 0.5f, 1.0f);
        if (ctx.white != nullptr)
        {
            const float pipX = left ? pos.x + size.x - 4.0f : pos.x + 2.0f;
            ui::ImageAt(gui, ctx.white, ImVec2(pipX, pos.y + size.y * 0.25f), ImVec2(2.0f, size.y * 0.5f), ImVec2(0, 0), ImVec2(1, 1), t.ember, 0.8f);
        }
    }
    void Text(host::Gui* gui, const ImVec2& pos, const Rgba& c, const char* s)
    {
        gui->SetCursorScreenPos(pos);
        gui->TextColored(Ink(c), "%s", s);
    }
    void TextRight(host::Gui* gui, float right, float y, const Rgba& c, const char* s)
    {
        Text(gui, ImVec2(right - gui->CalcTextSize(s).x, y), c, s);
    }
    void TextCenter(host::Gui* gui, float cx, float y, const Rgba& c, const char* s)
    {
        Text(gui, ImVec2(cx - gui->CalcTextSize(s).x * 0.5f, y), c, s);
    }

    namespace
    {
        uint32_t g_panelsDrawn = 0, g_panelsDrawnLast = 0; // a bit per PanelFrames index
        int g_partyRows = style::partyRow::membersMax;
    } // namespace
    void MarkPanelDrawn(size_t i)
    {
        g_panelsDrawn |= 1u << i;
    }
    void SetPartyRows(int rows)
    {
        g_partyRows = rows;
    }

    auto PanelFrames(const Layout& L) -> std::array<Rect, 5>
    {
        std::array<Rect, 5> frames{};
        if (!L.panels)
            return frames;
        // The party's status icons are on its left, inside its frame.
        const Rect in[5] = {L.chat, L.minimap, L.dps, dockgeo::Union(L.buffLane, L.party), L.equip};
        for (size_t i = 0; i < frames.size(); ++i)
            frames[i] = dockgeo::PanelFrame(in[i], L.panelInset, L.frameRise - L.panelInset);
        return frames;
    }

    void BuildDock(Context& ctx, std::vector<Quad>& out)
    {
        out.clear();
        const Layout& L = ctx.layout;
        const Theme& t  = T();
        const auto panels = PanelFrames(L);
        g_panelsDrawnLast = g_panelsDrawn, g_panelsDrawn = 0;
        if ((L.dock.w <= 0 || L.dock.h <= 0) && !L.panels)
            return;
        // Glass 9-slice over the dock rect.
        // Modern: the supplied dock frame (its slice read from the texture). Ember: the glass panel.
        UINT tw = 0, th = 0;
        IDirect3DTexture8* g = Modern() ? Tex(ctx, "dock_frame_9slice", &tw, &th) : nullptr;
        const bool supplied = g != nullptr && tw > 0;
        if (!supplied)
            g = Tex(ctx, "glass_panel_9slice", &tw, &th);
        // The dock, and the party's own frame in the Modern layout (Layout::partyFrame), in the same frame art.
        auto frame = [&](const Rect& r) {
            if (r.w <= 0 || r.h <= 0)
                return;
            if (g == nullptr || tw == 0 || th == 0)
            {
                if (ctx.white != nullptr)
                    out.push_back({ctx.white, r.x, r.y, r.w, r.h, 0, 0, 1, 1, t.glass});
                return;
            }
            const float sm = supplied ? static_cast<float>((tw - 1) / 2) : 11.0f;
            const float dm = std::min(supplied ? t.S(sm * kMockup) : t.S(11), std::min(r.w, r.h) * 0.5f);
            const float us = sm / static_cast<float>(tw), vs = sm / static_cast<float>(th);
            const float xs[4] = {r.x, r.x + dm, r.x + r.w - dm, r.x + r.w};
            const float ys[4] = {r.y, r.y + dm, r.y + r.h - dm, r.y + r.h};
            const float us4[4] = {0, us, 1 - us, 1}, vs4[4] = {0, vs, 1 - vs, 1};
            for (int row = 0; row < 3; ++row)
                for (int c = 0; c < 3; ++c)
                    out.push_back({g, xs[c], ys[row], xs[c + 1] - xs[c], ys[row + 1] - ys[row], us4[c], vs4[row], us4[c + 1], vs4[row + 1], Rgba{1, 1, 1, 1}});
        };
        if (L.panels)
        {
            // Each panel in the dock's art, tiles and all. No dividers: nothing is side by side in one frame.
            const auto push = [&](const SpriteQuad& q) { out.push_back(q); };
            constexpr size_t kChat = 0, kParty = 3;
            for (size_t i = 0; i < panels.size(); ++i)
            {
                if (!(g_panelsDrawnLast & (1u << i)))
                    continue;
                frame(panels[i]);
                if (i == kParty && t.partyScene)
                {
                    // Not on top of the panel, where the target, resting and XP bars are.
                    const auto rows = style::LayoutPartyArea(ImVec2(L.party.x, L.party.y), ImVec2(L.party.x + L.party.w, L.party.y + L.party.h), t.scale);
                    PartySceneUnder(ctx, dockgeo::UnderRows(panels[i], rows.RowTop(g_partyRows), std::max(1.0f, std::floor(t.scale)), t.S(4), t.S(t.partyArt), t.S(48)), push);
                }
                if (IDirect3DTexture8* mark = i == kChat && t.painting ? Tex(ctx, "band_mark") : nullptr; mark != nullptr)
                {
                    // The emblem, faint enough to read chat over.
                    const Rect& r = panels[i];
                    const float d = std::floor(std::min(r.h * 0.6f, r.w * 0.3f));
                    push(SpriteQuad{mark, std::floor(r.x + r.w - d - t.S(16)), std::floor(r.y + (r.h - d) * 0.5f), d, d, 0, 0, 1, 1, Rgba{1, 1, 1, 0.2f}});
                }
                BandQuads(ctx, panels[i], kArtEdge, t.scale, i == 0 ? BandOn::Dock : i == 3 ? BandOn::Party : BandOn::Other, push);
            }
            return;
        }
        frame(L.dock);
        // Modern's party frame has its own art (party_frame_9slice.png, ornate corners); the dock's if it is missing.
        UINT pw = 0, ph = 0;
        if (IDirect3DTexture8* pf = L.partyFrame.w > 0 ? Tex(ctx, "party_frame_9slice", &pw, &ph) : nullptr; pf != nullptr && pw > 2)
            g = pf, tw = pw, th = ph;
        frame(L.partyFrame);
        for (const Rect* r : {&L.dock, &L.partyFrame})
            BandQuads(ctx, *r, kArtEdge, t.scale, r == &L.dock ? BandOn::Dock : BandOn::PartyFrame, [&](const SpriteQuad& q) { out.push_back(q); });
        if (t.painting)
            DockPainting(ctx, L.dock, [&](const SpriteQuad& q) { out.push_back(q); });
        if (t.partyScene && L.partyFrame.w > 0)
            PartyScene(ctx, L.partyFrame, std::floor(t.S(t.partyArt)), [&](const SpriteQuad& q) { out.push_back(q); });
        // Dividers between the dock modules. The baked brass rule when it is installed.
        const float G = t.S(t.gap), y0 = L.chat.y + t.S(t.dividerInset), y1 = L.chat.y + L.chat.h - t.S(t.dividerInset);
        // With the party out of the dock, the DPS meter meets the equipment: no rule for the buff lane.
        std::vector<float> xs = {L.minimap.x - G * 0.5f, L.dps.x - G * 0.5f};
        if (L.partyFrame.w <= 0)
            xs.push_back(L.dps.x + L.dps.w + t.S(t.laneGapLeft) * 0.5f);
        xs.push_back(L.equip.x - G * 0.5f);
        IDirect3DTexture8* rule = ctx.textures != nullptr ? ctx.textures->Under(ctx.resourceDir, "ember_dock\\textures\\chrome\\", "divider_v") : nullptr;
        if (rule != nullptr)
        {
            for (const float x : xs)
                out.push_back({rule, std::floor(x) - 0.5f, y0, 2.0f, std::max(0.0f, y1 - y0), 0, 0, 1, 1, Rgba{1, 1, 1, 0.85f}});
        }
        else if (ctx.white != nullptr)
        {
            constexpr int kSeg = 12;
            for (const float x : xs)
                for (int i = 0; i < kSeg; ++i)
                {
                    const float a = static_cast<float>(i) / kSeg, b = static_cast<float>(i + 1) / kSeg;
                    const float mid = (a + b) * 0.5f;
                    const float k   = 1.0f - std::abs(mid - 0.5f) * 2.0f; // 0 at the ends, 1 in the middle
                    Rgba c          = t.amber;
                    c.a             = t.dividerAlpha * k;
                    out.push_back({ctx.white, std::floor(x), y0 + (y1 - y0) * a, 1.0f, (y1 - y0) * (b - a), 0, 0, 1, 1, c});
                }
        }
    }
} // namespace farplaneui::ember

namespace farplaneui::ember::style {
namespace {

auto ToRgba(ImU32 c) -> Rgba
{
    return Rgba{static_cast<float>((c >> IM_COL32_R_SHIFT) & 0xFF) / 255.0f, static_cast<float>((c >> IM_COL32_G_SHIFT) & 0xFF) / 255.0f,
        static_cast<float>((c >> IM_COL32_B_SHIFT) & 0xFF) / 255.0f, static_cast<float>((c >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f};
}

auto Chrome(Context& ctx, const char* name) -> IDirect3DTexture8*
{
    if (ctx.textures == nullptr || name == nullptr)
        return nullptr;
    return ctx.textures->Under(ctx.resourceDir, "ember_dock\\textures\\chrome\\", name);
}

auto ChromeHi(Context& ctx, bool hi, const char* stem, const char* stemHi) -> IDirect3DTexture8*
{
    if (hi)
    {
        if (IDirect3DTexture8* tex = Chrome(ctx, stemHi); tex != nullptr)
            return tex;
    }
    return Chrome(ctx, stem);
}

void SliceV(host::Gui* gui, IDirect3DTexture8* tex, ImVec2 a, ImVec2 b, int texW, int texH, int cap)
{
    if (gui == nullptr || tex == nullptr || texW <= 0 || texH <= 0)
        return;
    a.x = std::floor(a.x);
    a.y = std::floor(a.y);
    b.x = std::floor(b.x);
    b.y = std::floor(b.y);
    const float w = b.x - a.x;
    const float h = b.y - a.y;
    if (w <= 0.0f || h <= 0.0f)
        return;
    float capD = std::floor(static_cast<float>(cap) * (w / static_cast<float>(texW)));
    if (capD < 1.0f)
        capD = 1.0f;
    if (capD * 2.0f > h)
        capD = std::floor(h * 0.5f);
    const float uCap = static_cast<float>(cap) / static_cast<float>(texH);
    const Rgba white{1.0f, 1.0f, 1.0f, 1.0f};
    ui::ImageAt(gui, tex, a, ImVec2(w, capD), ImVec2(0.0f, 0.0f), ImVec2(1.0f, uCap), white);
    if (h - 2.0f * capD > 0.0f)
        ui::ImageAt(gui, tex, ImVec2(a.x, a.y + capD), ImVec2(w, h - 2.0f * capD), ImVec2(0.0f, uCap), ImVec2(1.0f, 1.0f - uCap), white);
    ui::ImageAt(gui, tex, ImVec2(a.x, b.y - capD), ImVec2(w, capD), ImVec2(0.0f, 1.0f - uCap), ImVec2(1.0f, 1.0f), white);
}

} // namespace

void DrawEdgeTab(Context& ctx, host::Gui* gui, ImVec2 a, ImVec2 b, EdgeTabSide side, EdgeTabState state, bool collapsed)
{
    if (gui == nullptr)
        return;
    a.x = std::floor(a.x);
    a.y = std::floor(a.y);
    b.x = std::floor(b.x);
    b.y = std::floor(b.y);
    const bool left = side == EdgeTabSide::Left;
    const bool hi   = ctx.layout.screenH / 1080.0f >= 1.5f;
    const char* stem   = "pop_tab_r_idle";
    const char* stemHi = "pop_tab_r_idle@2x";
    if (left && state == EdgeTabState::Hover)
    {
        stem   = "pop_tab_l_hover";
        stemHi = "pop_tab_l_hover@2x";
    }
    else if (left && state == EdgeTabState::Pressed)
    {
        stem   = "pop_tab_l_pressed";
        stemHi = "pop_tab_l_pressed@2x";
    }
    else if (left)
    {
        stem   = "pop_tab_l_idle";
        stemHi = "pop_tab_l_idle@2x";
    }
    else if (state == EdgeTabState::Hover)
    {
        stem   = "pop_tab_r_hover";
        stemHi = "pop_tab_r_hover@2x";
    }
    else if (state == EdgeTabState::Pressed)
    {
        stem   = "pop_tab_r_pressed";
        stemHi = "pop_tab_r_pressed@2x";
    }
    if (IDirect3DTexture8* body = ChromeHi(ctx, hi, stem, stemHi); body != nullptr)
        SliceV(gui, body, a, b, 16, 56, EdgeTab::kSliceY);
    else
    {
        const Rgba fill = state == EdgeTabState::Pressed ? Themed(0x101322f5)
                          : state == EdgeTabState::Hover ? Themed(0x1e233cf2)
                                                         : T().glass;
        const ImU32 rimC = state == EdgeTabState::Pressed ? kEmber
                           : state == EdgeTabState::Hover ? Alloy(0.90f, 0.95f)
                                                          : Alloy(kRim.edgeTopT, kRim.edgeTopA);
        const float rad = std::floor((b.x - a.x) * 0.5f);
        RoundRect(gui, a, ImVec2(b.x - a.x, b.y - a.y), fill, ToRgba(rimC), rad, 1.0f);
    }

    const bool chevLeft = side == EdgeTabSide::Right ? !collapsed : collapsed;
    IDirect3DTexture8* chev = ChromeHi(ctx, hi, chevLeft ? "pop_tab_chev_l" : "pop_tab_chev_r", chevLeft ? "pop_tab_chev_l@2x" : "pop_tab_chev_r@2x");
    ImU32 tint = Alloy(0.78f);
    if (state == EdgeTabState::Hover)
        tint = Alloy(0.94f);
    if (state == EdgeTabState::Pressed)
        tint = kEmber;
    const float iw = std::floor((b.x - a.x) * (EdgeTab::kIcon / EdgeTab::kW));
    const float cx = std::floor((a.x + b.x - iw) * 0.5f);
    const float cy = std::floor((a.y + b.y - iw) * 0.5f);
    if (chev != nullptr && iw > 0.0f)
        ui::ImageAt(gui, chev, ImVec2(cx, cy), ImVec2(iw, iw), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), ToRgba(tint));
}

} // namespace farplaneui::ember::style
