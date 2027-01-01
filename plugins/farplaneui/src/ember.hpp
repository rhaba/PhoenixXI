/**
 * Farplane UI - Ember Dock theme (incoming/ember_dock: WIRING.md, theme_ember_dock.ini).
 *
 * One glass dock along the bottom holds chat | minimap | DPS (+ bag gauges) | party | equipment,
 * with faded dividers between them; the strip panels above it are glass too. The dock itself is
 * drawn by the mask's under-UI sprite pass (so it sits under every window); module contents draw
 * with the texture helpers here. Ashita's ImGui wrapper exposes no ImDrawList, so rounded shapes
 * are textures: glass 9-slice, pill track / white pill fill (tinted), equipment slots.
 * Textures: <Ashita>\resources\farplaneui\ember_dock\. Every helper falls back to flat quads.
 */
#pragma once

#include "docklayout.hpp"
#include "module.hpp"
#include "mask.hpp"

#include <array>

namespace farplaneui::ember
{
    constexpr auto Hex(uint32_t rgba) -> Rgba
    {
        return Rgba{static_cast<float>((rgba >> 24) & 0xFF) / 255.0f, static_cast<float>((rgba >> 16) & 0xFF) / 255.0f,
            static_cast<float>((rgba >> 8) & 0xFF) / 255.0f, static_cast<float>(rgba & 0xFF) / 255.0f};
    }

    // The party's own frame, px at 1080p: its width without the buff lane, a row's height, and the room above and below
    // the rows. It is only as tall as its rows, and grows upward.
    struct PartyFrameSize
    {
        float w, rowH, rowTop, rowBottom;
    };
    // theme_ember_dock.ini values, px at 1080p (scaled by screenH / 1080).
    struct Theme
    {
        // Unified Ember Glass. Amber is Ember Brass (Alloy ~0.78). MP bars stay aether; MP text uses a lighter face.
        Rgba glass{Hex(0x141729e0)}, glassDeep{Hex(0x0e1020eb)}, track{Hex(0x090b16eb)}, edge{Hex(0xe8c27ad9)}, edgeDim{Hex(0xc08a3e80)};
        Rgba ember{Hex(0xd9773aff)}, emberLow{Hex(0xa9471bff)}, amber{Hex(0xe8c27aff)}, ivory{Hex(0xffffffff)}, muted{Hex(0xb5a994ff)};
        Rgba dim{Hex(0x8c8270ff)}, mp{Hex(0x62c3c9ff)}, ok{Hex(0x7cc9a0ff)}, bad{Hex(0xe5533aff)}, timestamp{Hex(0xce966bff)};
        Rgba tabIdle{Hex(0x272e40b4)}, faintTrack{Hex(0xffffff19)}, rowSep{Hex(0xe6b47912)};
        Rgba emberText{Hex(0xd9773aff)}; // the accent as text: ember itself, unless the theme's is too dark to read
        Rgba selected{Hex(0xd9773aff)};  // the fill of what is selected (a chat tab, the party row of your target)
        float corner{1};       // multiplies every rounded corner (Corner()): 0 = square
        bool plainCards{false}; // cards inside a panel are plain recesses: the panel's own art (rivets) is for panels
        Rgba progress{Hex(0xd9773aff)}; // the fill of a progress bar: ember itself, unless the theme keeps that for buttons and warnings
        Rgba hpMid{Hex(0x00000000)}, hpLow{Hex(0x00000000)}; // the party's HP bars at half and at 30% (hidden: the theme's danger colour at 30% only)
        bool roundMap{false};   // the minimap shows through a round hole in a plate (MapPlate)
        bool hpMarks{false};    // marks on the party's HP bars at hptext::kSteps
        bool hpColours{false};  // the party's HP percentage changes colour at hptext::kSteps
        bool pillPanels{false}; // a pill (target, resting, XP) is drawn with the panel art, not as a plain box
        PartyFrameSize partyFrame{380, 38, 34, 10}; // the party's own frame, in the Modern layout (Layout::partyFrame)
        float tileBand{0};      // height of the band of tiles along the top of the dock, party frame, pop-outs and Settings (0: none)
        float tileRoom{0};      // what the dock grows by for it, on top of dockH: the player's setting is left alone
        bool bandLine{true};    // a line in the accent under the band (Whitegate's); Winter's icicles hang free
        float bandAspect{2};    // the band's tile is this many times as wide as it is tall. Past 2 it is a picture
        float partyArt{0};      // height of the picture along the top of the party's own frame, in place of the band there (0: the band)
        bool painting{false};   // a landscape rises out of the dock's top (tileband.hpp's kPaintingAbove), with the theme's emblem on it
        bool partyScene{false}; // partyArt is one wide picture, and in the Panels layout it is on the party's panel too, under the members
        bool spark{false};      // the XP bar ends in a glowing tip
        bool accentInk{false};  // text on an accent fill is style::kOnEmber, not the text colour, which would not read there
        bool light{false};      // dark text on a light panel: text is drawn through Readable, and its shadow is a pale halo
        bool mockupRows{false}; // in that frame: the modern UI mockup's tab and rows, not a title and Ember's rows
        float margin{10}, padding{12}, gap{16}, dividerInset{4}, dividerAlpha{90.0f / 255.0f}, radius{10};
        float chatW{700}, tabH{18}, tabPadX{9}, tabGap{6}, inputH{24};
        // v2 (buff lane): DPS narrowed, bag gauges stacked under it, six-row party.
        float dpsW{200}, dpsHeaderH{18}, dpsRowH{20};
        float invH{19}, invGap{10}, invStackGap{3}, warnAt{0.85f}, fullAt{1.0f};
        float partyW{410}, nameW{130}, hpH{14}, hpY{3}, mpTpY{20}, mpTpH{2.5f}, mpSplit{0.62f}, lowHp{0.30f}, buffSize{16}, buffGap{2};
        // Buff lane ([ember_dock.buffs])
        float laneGapLeft{16}, laneGapRight{10}, iconSize{18}, iconCompact{14}, iconGap{2}, overflowExtra{8};
        float timerH{2}, timerGap{2}, timerLowAt{0.15f}, expireAt{0.12f}, expireSec{10};
        int popupMaxCols{8};
        Rgba debuffFill{Hex(0x3a1218e6)}, debuffEdge{Hex(0xe5482fc8)}, buffFill{Hex(0x101324e6)}, buffEdge{Hex(0xe6b4793c)};
        Rgba expireGlow{Hex(0xffb34796)}, overflowFill{Hex(0xcf733ee6)}, overflowEdge{Hex(0xe6b479ff)}, overflowText{Hex(0x1a1020ff)};
        float cell{32}, cellGap{4}, gilH{20};
        float stripGap{8};  // unused by the top pills; PlaceTopPills rises 61 logical px above the dock
        float dockH{235};   // dock height incl. the bottom margin ([layout] dockSize; mockup 196)
        float scale{1.0f};
        auto S(float v) const -> float { return v * scale; }
    };
    auto T(void) -> Theme&;
    auto On(void) -> bool&; // [layout] emberDock
    // The player's switches for Flower field and Moonlit lake; UseDockTheme applies them.
    auto ShowPainting(void) -> bool&; // [layout] dockPainting: the landscape on the dock and the party's panel
    auto ShowMapRing(void) -> bool&;  // [layout] mapRing: the burning ring around a round minimap

    // Where the dock's panels go (docklayout.hpp lists the layouts). Any theme works in any of them.
    auto CurrentDockLayout(void) -> DockLayout;
    void UseDockLayout(DockLayout layout);

    // The dock's look (docktheme.hpp lists them). Same sizes in a given layout; colours, metal and
    // textures differ. A theme's art lives in its own folder; the texture cache redirects ember_dock\ there, so
    // Ember's art stands in for any piece a theme lacks.
    auto CurrentDockTheme(void) -> DockTheme;
    void UseDockTheme(DockTheme theme); // the colours of T() and style:: follow; T()'s sizes are kept

    // A colour the player can set, or leave to its default.
    struct ColourSetting
    {
        bool custom{false};
        Rgba colour{};
    };
    // HUD text colours ([layout] text_<theme>_<role>), kept per theme. Text defaults to the FFXI client's white
    // (Metalworks: enamel white); secondary text and hints to the theme's own. UseDockTheme applies the current theme's.
    enum class TextRole : uint8_t { Text, Secondary, Hint };
    constexpr int kTextRoles = 3;
    auto TextSetting(DockTheme theme, TextRole role) -> ColourSetting&;
    auto TextDefault(DockTheme theme, TextRole role) -> Rgba;
    auto TextRoleName(TextRole role) -> const char*; // "text", "secondary", "hint"

    auto FromU32(ImU32 c) -> Rgba; // a style:: palette colour as Rgba

    auto Tex(Context& ctx, const char* name, UINT* w = nullptr, UINT* h = nullptr) -> IDirect3DTexture8*;

    // A colour written into the code for Ember (0xRRGGBBAA). Ember and Modern draw it as written; Metalworks has its
    // own for each glass, metal, accent and text colour, and leaves colours with a meaning alone.
    auto Themed(uint32_t rgba) -> Rgba;
    // A corner radius as the dock theme draws it. RoundRect and Bar apply it; only direct rounding pushes need it.
    inline auto Corner(float radius) -> float { return radius * T().corner; }

    // Whether the panels are light now, so that text on them must be dark.
    auto Light(void) -> bool;
    // A text colour as it reads on the theme's panels: in a light theme, deepened until it does. The text of an accent fill
    // (style::kOnEmber) is left alone. Text() applies it; Ink is for text drawn with ImGui directly.
    auto Readable(const Rgba& c) -> Rgba;
    auto Ink(const Rgba& c) -> ImVec4;
    auto Ink(const ImVec4& c) -> ImVec4;
    auto OnAccent(void) -> Rgba; // text and knobs on a fill of the accent colour
    auto TextShadow(void) -> Rgba; // what goes under text on a bar: black, or a pale halo in a light theme
    // While one lives, text is drawn over the game's world and not on a panel: colours stay as given.
    class OverWorld
    {
    public:
        OverWorld(void);
        ~OverWorld(void);
        OverWorld(const OverWorld&)                    = delete;
        auto operator=(const OverWorld&) -> OverWorld& = delete;
    };
    auto WorldIvory(void) -> Rgba; // the theme's text colour over the world: ivory in a light theme, whose own is ink

    // Inside an ImGui window (absolute screen positions).
    void Glass(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float alpha = 1.0f, bool card = false); // card: inside a panel
    // The theme's band of tiles along the top of a panel, `inset` px inside its edge (1 for RoundRect's, kArtEdge for
    // the panel art's), at scale k. Draws nothing in a theme without one.
    void TileBand(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float inset, float k);
    constexpr float kArtEdge = 3; // the panel art's edge lines
    auto TileBandBottom(float inset, float k, bool partyFrame = false) -> float; // from the panel's top to under the band; 0 without one
    void Pill(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, const Rgba& tint, float alpha = 1.0f); // solid, tinted
    void Track(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float alpha = 1.0f);                 // dark + dim edge
    // Pill bar: track (dark, or `faint` = thin white track, or none) and a fill never narrower than its height.
    enum class TrackKind : uint8_t { Dark, Faint, None };
    void Bar(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float frac, const Rgba& fill, TrackKind track = TrackKind::Dark,
        float alpha = 1.0f);
    void Slot(Context& ctx, host::Gui* gui, const ImVec2& pos, float size, bool filled);
    // Rounded rectangle with an optional border (ImGui frame, so any radius / colour).
    void RoundRect(host::Gui* gui, const ImVec2& pos, const ImVec2& size, const Rgba& fill, const Rgba& edge, float radius, float border);
    // A filled circle: round in every theme.
    void Disc(host::Gui* gui, const ImVec2& centre, float radius, const Rgba& fill);
    // Rounded frame over a square (minimap): glass-coloured outside corners + edge line.
    void RoundFrame(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size);
    // The glowing tip of a bar `size` big at `pos`, filled to `frac`, in the themes that have one.
    void Spark(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float frac);
    // The plate over a round map `side` px big (roundmap.hpp), or null where the theme's map is square.
    auto MapPlate(Context& ctx, float side) -> IDirect3DTexture8*;
    // Modern's frames, cut from the supplied mockup. Each draws past the current window's clip and returns false
    // (drawing nothing) in Ember or when the art is missing, so the caller draws its own.
    // The status bar frame (Target, Resting, XP): `pos`/`size` is the bar's body; its gems stand out above and below.
    auto BarFrame(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size) -> bool;
    // The location ribbon under the compass.
    auto RibbonFrame(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size) -> bool;
    // The modern UI mockup's party, in 1080p px (T().S): the rows start under the "PARTY (n/6)" tab, which rises above
    // the frame.
    namespace modern
    {
        constexpr PartyFrameSize partyFrame{323, 38, 14, 10};
        constexpr float tabH = 27, tabRise = 10;
        // The Target / Resting / XP row starts this far into the dock, clear of the compass and its ribbon; to fit
        // beside the party frame its bars narrow to no less than this share of their width.
        constexpr float statusRowStart = 380, statusRowMinFit = 0.5f;
        // The mockup's party bars: each a darker body under a lighter top.
        struct BarFill
        {
            Rgba lo, hi;
        };
        constexpr BarFill hpFill{Hex(0xE05A32ff), Hex(0xF37346ff)}, mpFill{Hex(0x2573C6ff), Hex(0x3E92FFff)}, tpFill{Hex(0x209590ff), Hex(0x35C4BDff)};
    }
    // Modern: the supplied "PARTY (n/6)" tab, centred on cx with its top at top, the text drawn on it. False in Ember.
    auto PartyTab(Context& ctx, host::Gui* gui, float cx, float top, const char* text) -> bool;
    // Modern: the supplied gil pill (its coin at the left end) over pos/size. Returns the right end's width, the
    // amount's right padding; 0 (nothing drawn) in Ember or without the art.
    auto GilPill(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size) -> float;
    // Modern's compass rose (its drawn letters cleared), or nullptr.
    auto CompassRose(Context& ctx, UINT* w, UINT* h) -> IDirect3DTexture8*;
    // Dock peek tab (edge_tab_l / edge_tab_r). Pop-out panels use style::DrawEdgeTab.
    void EdgeTab(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, bool left);
    void Text(host::Gui* gui, const ImVec2& pos, const Rgba& c, const char* s);
    void TextRight(host::Gui* gui, float right, float y, const Rgba& c, const char* s);
    void TextCenter(host::Gui* gui, float cx, float y, const Rgba& c, const char* s);

    // The dock, as sprite quads for the mask's under-UI pass.
    using Quad = SpriteQuad;
    void BuildDock(Context& ctx, std::vector<Quad>& out);
    // The Panels layout's frames, in Layout order: chat, minimap, DPS, party with its status icons, equipment. All empty in a dock.
    auto PanelFrames(const Layout& L) -> std::array<Rect, 5>;
    // A panel drew in frame i of PanelFrames this frame. BuildDock draws only the frames drawn in last frame, so a panel the
    // player hid or undocked leaves no empty frame behind.
    void MarkPanelDrawn(size_t i);
    // How many rows the party's panel has (the pet's too): its picture goes under them in the Panels layout.
    void SetPartyRows(int rows);
} // namespace farplaneui::ember
