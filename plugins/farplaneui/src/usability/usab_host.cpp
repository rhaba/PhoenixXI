// Wires the usability pack into the plugin frame. Drawing goes through IGuiManager (usab::Pen).
#include "usab_host.hpp"

#include "../cfgui.hpp"
#include "dockgeometry.hpp"
#include "ember.hpp"
#include "ember_craft.h"
#include "ember_usability.h"
#include "usability/tour_list.hpp"
#include "../fishresult.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace farplaneui::ember::usab::usab_ashita {
void Install(IAshitaCore* core, Usability* u);
void Uninstall(IAshitaCore* core);
void Frame(IAshitaCore* core, Input& in, profiles::Context& ctx, bool drawn);
void OnIncomingPacket(const packets::Packet& in, double now, profiles::Context& ctx);
}

namespace farplaneui::ember::usab::host {
namespace {

Usability& U()
{
    static Usability u;
    return u;
}

IAshitaCore* gCore = nullptr;
bool gReady = false;
bool gBuilt = false;
bool gSeeded = false;
farplaneui::ember::DockLayout gSeededDock{}; // the dock layout whose places the editor has
std::optional<farplaneui::ember::arrange::Arrangement> gArrange; // asked for, done at the next frame
std::string gArrangeNote;
int gTexTries = 0;
Input gIn;
bool gScaleAsked = false;             // /fpui scale was typed: say what does not fit
std::vector<std::string> gScaleNotes; // and that, a line a frame
bool gArrangeRemembered = false;      // a starting arrangement's Undo already has the places from before
profiles::Context gCtx;

void SplitKey(const char* dotted, std::string& section, std::string& key)
{
    section = "ember_dock";
    key = dotted != nullptr ? dotted : "";
    if (dotted == nullptr)
        return;
    const char* dot = std::strchr(dotted, '.');
    if (dot == nullptr)
        return;
    section = std::string("ember_dock.") + std::string(dotted, dot);
    key = dot + 1;
}

auto ReadKey(IConfigurationManager* cfg, const char* alias, const char* dotted) -> const char*
{
    static std::string hold;
    if (cfg == nullptr || dotted == nullptr)
        return nullptr;
    std::string section, key;
    SplitKey(dotted, section, key);
    const char* v = cfg->GetString(alias, section.c_str(), key.c_str());
    if (v == nullptr || v[0] == '\0')
        return nullptr;
    hold = v;
    return hold.c_str();
}

void WriteKey(IConfigurationManager* cfg, const char* alias, const char* dotted, const std::string& value)
{
    if (cfg == nullptr || dotted == nullptr)
        return;
    std::string section, key;
    SplitKey(dotted, section, key);
    cfg->SetValue(alias, section.c_str(), key.c_str(), value.c_str());
}

auto LoadStem(Context& ctx, const char* stem, bool x2) -> ImTextureID
{
    if (ctx.textures == nullptr || stem == nullptr)
        return 0;
    auto take = [&](const std::string& name) -> ImTextureID {
        IDirect3DTexture8* tex = ctx.textures->Under(ctx.resourceDir, "ember_dock\\textures\\usability\\", name);
        return static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(tex));
    };
    if (x2)
    {
        const ImTextureID hi = take(std::string(stem) + "@2x");
        if (hi != 0)
            return hi;
    }
    return take(stem);
}

void LoadTextures(Context& ctx)
{
    if (gTexTries < 0 || ctx.layout.screenH < 100.0f)
        return;
    const bool x2 = (ctx.layout.screenH / 1080.0f) >= 1.5f;
    Textures& t = GetTextures();
    t.icons = LoadStem(ctx, "usab_icons", x2);
    t.iconsW = 128;
    t.iconsH = 80;
    const char* icons[5] = {"alert_icon_loot", "alert_icon_debuff", "alert_icon_ko", "alert_icon_tell", "alert_icon_bell"};
    for (int i = 0; i < 5; ++i)
        t.alertIcon[i] = LoadStem(ctx, icons[i], x2);
    t.editFrame = LoadStem(ctx, "edit_frame_9slice", x2);
    t.editChip = LoadStem(ctx, "edit_chip_9slice", x2);
    t.editChipIdle = LoadStem(ctx, "edit_chip_idle_9slice", x2);
    t.keycap = LoadStem(ctx, "keycap_9slice", x2);
    t.resizeGrip = LoadStem(ctx, "resize_grip", x2);
    const char* arrows[4] = {"tour_arrow_up", "tour_arrow_down", "tour_arrow_left", "tour_arrow_right"};
    for (int i = 0; i < 4; ++i)
        t.tourArrow[i] = LoadStem(ctx, arrows[i], x2);
    t.tourRing = LoadStem(ctx, "tour_ring", x2);
    t.tourDotOn = LoadStem(ctx, "tour_dot_on", x2);
    t.tourDotOff = LoadStem(ctx, "tour_dot_off", x2);
    t.queuePip = LoadStem(ctx, "queue_pip", x2);
    const char* prio[3] = {"normal", "high", "critical"};
    for (int i = 0; i < 3; ++i)
    {
        t.bannerAccent[i] = LoadStem(ctx, (std::string("banner_accent_") + prio[i]).c_str(), x2);
        t.bannerRim[i] = LoadStem(ctx, (std::string("banner_rim_") + prio[i] + "_9slice").c_str(), x2);
    }
    if (t.icons != 0 || ++gTexTries > 600)
        gTexTries = -1;
}

// The UI scale the dock's rects already have in them. The old mask layout's have none.
auto DockUiScale() -> float
{
    return ember::On() ? access::UiScale() : 1.0f;
}

// The dock panels' stock places: where the layout puts them this frame, which the party, the theme, the UI scale and the
// dock's height all change. A panel the player has not moved goes along, so a drag starts where it is drawn.
void Restock(Context& ctx)
{
    const float scale = ctx.layout.screenH > 1.0f ? ctx.layout.screenH / 1080.0f : 0.0f;
    if (scale <= 0.0f)
        return;
    edit::Layout& layout = U().layout;
    const float size     = scale * DockUiScale(); // a place's size is saved without the UI scale
    const std::pair<const char*, const Rect*> panels[] = {{"chat", &ctx.layout.chat}, {"minimap", &ctx.layout.minimap},
        {"dock_dmg", &ctx.layout.dps}, {"party", &ctx.layout.party}, {"gear", &ctx.layout.equip}};
    for (const auto& [id, r] : panels)
    {
        const edit::PanelSpec* spec = layout.Spec(id);
        if (spec == nullptr || r->w < 1.0f || r->h < 1.0f)
            continue;
        const bool moved     = layout.Moved(id); // from the last stock place, so before it changes
        edit::PanelSpec next = *spec;
        // Saved without the panel's own scale too, which the dock has in the rect. The chat's is not in its box.
        const bool boxed     = !moved && (spec->flags & edit::kScalesInside) == 0;
        const float own      = size * (boxed ? layout.PanelScale(id) : 1.0f);
        next.def             = RectL{r->x / scale, r->y / scale, r->w / own, r->h / own};
        if (std::strcmp(id, "party") == 0)
        {
            // In its own frame the party is as tall as its rows, down to one, and no wider than it needs. In the dock it keeps six.
            const bool framed = CurrentDockLayout() == DockLayout::Modern;
            next.minW = framed ? 280.0f : 360.0f, next.minH = framed ? 30.0f : 169.0f;
            next.flags = framed ? next.flags | edit::kNoSwap : next.flags & ~static_cast<uint32_t>(edit::kNoSwap);
        }
        layout.Register(next);
        if (moved)
            continue;
        edit::Placement& place = layout.Get(id);
        place.r                = next.def;
        place.dockIndex        = next.dockIndex;
    }
}

void Seed(Context& ctx)
{
    const float scale = ctx.layout.screenH > 1.0f ? ctx.layout.screenH / 1080.0f : 0.0f;
    if (scale <= 0.0f || ctx.layout.screenW < 100.0f)
        return;
    edit::Layout& layout = U().layout;
    layout.ResetAll();
    Restock(ctx);
    // Target and cast bar are not seeded. Their stock rects are 1080p tokens (575×46, 320×40).
    // Dividing an already-floored screen rect back by scale would store 574.5 instead of 575.
    if (const edit::PanelSpec* spec = layout.Spec("alerts"))
    {
        edit::PanelSpec next = *spec;
        next.def.y = U().alerts.settings.topY;
        next.def.x = (ctx.layout.screenW / scale - next.def.w) * 0.5f;
        layout.Register(next);
        edit::Placement& place = layout.Get("alerts");
        place.r = next.def;
        place.scale = 1.0f;
    }
    layout.dirty_ = false;
    gSeeded = true;
    gSeededDock = CurrentDockLayout();
    U().StartDock(gSeededDock);
}

// Where a panel is drawn: its place at its scale and the UI's, kept on the screen.
auto PlacedPx(const edit::Layout& layout, const char* id, float k, float sizeMul, float screenW, float screenH) -> Rect
{
    const ImVec2 a = layout.PxMin(id, k);
    const ImVec2 b = layout.PxMax(id, k, sizeMul);
    const edit::PanelSpec* spec = layout.Spec(id);
    const bool inside           = spec != nullptr && (spec->flags & edit::kScalesInside) != 0;
    const float grown           = sizeMul * (inside ? 1.0f : layout.PanelScale(id));
    const Rect r{a.x, a.y, std::max(1.0f, b.x - a.x), std::max(1.0f, b.y - a.y)};
    return dockgeo::KeepOnScreen(r, r.w / grown, r.h / grown, screenW, screenH, EdgeInset(k));
}

// The party in its own frame, where the player put it: as tall as its rows, growing upward from the bottom edge they gave it.
void PushPartyFrame(Context& ctx, float k, float sizeMul)
{
    edit::Layout& layout        = U().layout;
    const edit::PanelSpec* spec = layout.Spec("party");
    if (spec == nullptr)
        return;
    const float rowsH = spec->def.h;
    if (!layout.Moved("party"))
        return;
    edit::Placement& place = layout.Get("party");
    dockgeo::KeepBottom(place.r.y, place.r.h, rowsH, sizeMul);
    Layout& L          = ctx.layout;
    const float rows   = std::max(1.0f, std::round(L.party.h / std::max(1.0f, L.partyRowH)));
    const float bottom = std::floor((place.r.y + place.r.h * sizeMul) * k);
    L.partyRowH        = std::floor(L.partyRowH * place.scale);
    Rect to;
    to.x = std::floor(place.r.x * k);
    to.w = std::floor(place.r.w * k * sizeMul * place.scale);
    to.h = rows * L.partyRowH;
    to.y = bottom - to.h;
    to.x = dockgeo::KeepOnScreen(to, place.r.w * k, to.h, L.screenW, L.screenH, EdgeInset(k)).x; // it grows upward, so only sideways
    const auto& theme = ember::T();
    dockgeo::MoveParty(L.party, L.partyFrame, L.buffLane, to, theme.mockupRows ? theme.S(modern::tabRise) : 0.0f);
    // The dock ends short of the frame, as it does of the stock one, or a frame moved over its end covers the equipment.
    const float G = theme.S(theme.gap), P = theme.S(theme.padding), right = L.dock.x + L.dock.w;
    const float end   = dockgeo::DockEnd(right, L.equip.x, L.dps.x, theme.S(160.0f), G, L.equip.w + P + G, L.partyFrame, L.dock);
    const float shift = end - right;
    if (std::fabs(shift) < 0.5f)
        return;
    L.dock.w += shift;
    if (!layout.Moved("gear"))
        L.equip.x += shift;
    if (!layout.Moved("dock_dmg"))
        L.dps.w = std::max(1.0f, L.equip.x - G - L.dps.x), L.inventory.w = L.dps.w;
}

// Says so when a scale the player just asked for is more than there is room for.
void NoteScales(const Context& ctx)
{
    if (!std::exchange(gScaleAsked, false) || !ember::On())
        return;
    const auto note = [](const char* what, float asked, float fits) {
        if (asked - fits < 0.01f)
            return;
        char b[128];
        std::snprintf(b, sizeof b, "FarplaneUI: %s %.2fx does not fit beside the rest of the dock. Shown at %.2fx.", what, asked, fits);
        gScaleNotes.emplace_back(b);
    };
    note("UI", access::UiScale(), ctx.layout.dockUi);
    const dockarrange::Scales asked = DockScales(), &fits = ctx.layout.dockScales;
    note("minimap", asked.minimap, fits.minimap);
    note("dock_dmg", asked.dps, fits.dps);
    note("party", asked.party, fits.party);
    note("gear", asked.gear, fits.gear);
}

// A starting arrangement is of panels at scale 1. True once they are: the dock's places are for the scales of the frame before.
auto UnscaleForArrange() -> bool
{
    edit::Layout& layout = U().layout;
    bool plain           = true;
    for (const char* id : {"chat", "minimap", "dock_dmg", "party", "gear"})
        plain = plain && std::fabs(layout.PanelScale(id) - 1.0f) < 0.001f;
    if (plain)
        return true;
    U().editor.Remember();
    for (const char* id : {"chat", "minimap", "dock_dmg", "party", "gear"})
        layout.Get(id).scale = 1.0f;
    gArrangeRemembered = true;
    return false;
}

// The panels to a starting arrangement, from where the layout has them this frame (before Push moves any): those are the
// dock's places. Nothing moves if it would not fit.
void ApplyArrangement(Context& ctx, arrange::Arrangement a)
{
    const Layout& L = ctx.layout;
    if (!L.panels)
    {
        gArrangeNote = "FarplaneUI: starting arrangements are for the Panels layout. /fpui dock panels dock|corners|left";
        return;
    }
    const auto& t = ember::T();
    const arrange::Panels<Rect> stock{L.chat, L.minimap, L.dps, L.party, L.equip};
    const arrange::Room room{L.screenW, L.screenH, L.panelInset, L.frameRise - L.panelInset, t.S(t.gap) - 2 * L.panelInset,
        L.buffLane.w + t.S(t.laneGapRight), t.S(t.margin), t.S(arrange::kMenuClear), t.S(64)};
    const arrange::Panels<Rect> p = arrange::Arrange(a, stock, room);
    if (!arrange::Fits(arrange::Frames(p, room), L.screenW, L.screenH))
    {
        gArrangeNote = std::string("FarplaneUI: ") + arrange::Label(a) + " doesn't fit this screen. Nothing moved.";
        return;
    }
    edit::Layout& layout = U().layout;
    if (!std::exchange(gArrangeRemembered, false))
        U().editor.Remember();
    const float k = L.screenH / 1080.0f;
    const std::pair<const char*, const Rect*> panels[] = {{"chat", &p.chat}, {"minimap", &p.map}, {"dock_dmg", &p.dps}, {"party", &p.party}, {"gear", &p.gear}};
    for (const auto& [id, r] : panels)
    {
        if (layout.Spec(id) == nullptr)
            continue;
        edit::Placement& place = layout.Get(id);
        place.r                = dockgeo::ToPlace<RectL>(*r, k, DockUiScale());
        place.scale            = 1.0f;
    }
    layout.dirty_ = true;
    gArrangeNote  = std::string("FarplaneUI: panels arranged: ") + arrange::Label(a) + ". Undo in /fpui edit puts them back.";
}

void Push(Context& ctx)
{
    const edit::Layout& layout = U().layout;
    const float k = ctx.layout.screenH > 1.0f ? ctx.layout.screenH / 1080.0f : 1.0f;
    const float sizeMul = access::UiScale();
    const bool editing = U().editor.Active();
    // The dock's rects have the UI scale in them, so a panel nobody moved is in place. The old mask layout's do not.
    const bool writeAll = !ember::On() && (editing || std::fabs(sizeMul - 1.0f) > 0.001f);
    auto apply = [&](const char* id, Rect& dst) -> bool {
        // The old mask layout knows no panel's scale, either.
        const bool scaled = !ember::On() && std::fabs(layout.PanelScale(id) - 1.0f) > 0.001f;
        if (layout.Spec(id) == nullptr || (!writeAll && !scaled && !layout.Moved(id)))
            return false;
        dst = PlacedPx(layout, id, k, sizeMul, ctx.layout.screenW, ctx.layout.screenH);
        return true;
    };
    apply("chat", ctx.layout.chat);
    ctx.layout.chatZoom = (ember::On() && !layout.Moved("chat") ? ctx.layout.dockUi : sizeMul) * layout.PanelScale("chat");
    apply("minimap", ctx.layout.minimap);
    const bool dps = apply("dock_dmg", ctx.layout.dps);
    const bool framed = ctx.layout.partyFrame.w > 0.0f;
    // Modern's party without its frame is hidden, undocked or not drawn yet: its place is for the frame.
    const bool ownFrame = ember::On() && CurrentDockLayout() == DockLayout::Modern;
    const bool party    = !ownFrame && apply("party", ctx.layout.party);
    if (framed)
        PushPartyFrame(ctx, k, sizeMul);
    apply("gear", ctx.layout.equip);
    // Target and cast bar stay on PlaceTopPills. A saved edit is 1080p logical and that function scales it.
    if (dps)
    {
        ctx.layout.inventory.x = ctx.layout.dps.x;
        ctx.layout.inventory.w = ctx.layout.dps.w;
        ctx.layout.inventory.y = ctx.layout.dps.y + ctx.layout.dps.h - ctx.layout.inventory.h;
    }
    if (ctx.layout.panels)
    {
        // Panels: the status icons belong to the party, and go where it goes.
        if (party)
        {
            auto& theme           = ember::T();
            ctx.layout.buffLane.x = ctx.layout.party.x - theme.S(theme.laneGapRight) - ctx.layout.buffLane.w;
            ctx.layout.buffLane.y = ctx.layout.party.y;
            ctx.layout.buffLane.h = ctx.layout.party.h;
        }
    }
    else if (!framed && (dps || party))
    {
        auto& theme = ember::T();
        ctx.layout.buffLane.x = ctx.layout.dps.x + ctx.layout.dps.w + theme.S(theme.laneGapLeft);
        ctx.layout.buffLane.y = ctx.layout.dps.y;
        ctx.layout.buffLane.h = ctx.layout.dps.h;
        ctx.layout.buffLane.w = std::max(0.0f, ctx.layout.party.x - theme.S(theme.laneGapRight) - ctx.layout.buffLane.x);
    }
    if (const edit::Placement* place = layout.Find("alerts"))
        U().alerts.anchorY = place->r.y;
}

auto MakeInput(const Context& ctx, IGuiManager* gui, double now) -> Input
{
    Input in;
    in.screenW = ctx.layout.screenW > 1.0f ? ctx.layout.screenW : 1920.0f;
    in.screenH = ctx.layout.screenH > 1.0f ? ctx.layout.screenH : 1080.0f;
    in.scale = in.screenH / 1080.0f;
    const auto& l = ctx.layout;
    const auto frames = PanelFrames(l); // the Panels layout has these in the dock's place
    std::vector<Rect> bottom{l.targetbar, l.ticks, l.points, l.dock, l.partyFrame};
    if (l.panels)
        bottom.insert(bottom.end(), frames.begin(), frames.end());
    in.floorY = tourlist::Floor(bottom, in.screenH);
    in.now = now;
    if (gui != nullptr)
    {
        const ImGuiIO& io = gui->GetIO();
        in.dt = io.DeltaTime > 0.0f ? io.DeltaTime : 0.016f;
        in.mouse = io.MousePos;
        in.mouseDown = io.MouseDown[0];
        in.mouseClicked = io.MouseClicked[0];
        in.mouseReleased = io.MouseReleased[0];
        in.wheel = io.MouseWheel;
        in.shift = io.KeyShift;
        in.ctrl = io.KeyCtrl;
        in.alt = io.KeyAlt;
    }
    return in;
}

// The game draws its pointer only while the mouse is its own, and the editor takes it: the GUI draws one meanwhile, which
// also shows the resize arrows over a panel's edges. Set only on the way in and out, so it never turns off one it didn't turn on.
void ShowPointer(IGuiManager* gui, bool show)
{
    static bool shown = false;
    if (gui == nullptr || show == shown)
        return;
    gui->GetIO().MouseDrawCursor = show;
    shown                        = show;
}

} // namespace

auto PanelLogical(const char* id, float& x, float& y, float& w, float& h) -> bool
{
    if (!gBuilt || id == nullptr)
        return false;
    const edit::PanelSpec* spec = U().layout.Spec(id);
    const edit::Placement* place = U().layout.Find(id);
    if (spec == nullptr && place == nullptr)
        return false;
    const RectL r = place != nullptr ? place->r : spec->def;
    x = r.x;
    y = r.y;
    w = r.w;
    h = r.h;
    return true;
}

auto PanelPx(const char* id, float screenScale, float& x, float& y, float& w, float& h) -> bool
{
    if (id == nullptr || !gBuilt)
        return false;
    const std::string key = id;
    if (U().layout.Spec(key) == nullptr)
        return false;
    const float k = screenScale > 0.0f ? screenScale : 1.0f;
    const Rect r  = PlacedPx(U().layout, id, k, access::UiScale(), gIn.screenW, gIn.screenH);
    x = r.x;
    y = r.y;
    w = r.w;
    h = r.h;
    return true;
}

auto PanelAtDefault(const char* id) -> bool
{
    if (!gBuilt || id == nullptr)
        return true;
    const edit::PanelSpec* spec = U().layout.Spec(id);
    const edit::Placement* place = U().layout.Find(id);
    if (spec == nullptr || place == nullptr)
        return true;
    const RectL& a = place->r;
    const RectL& b = spec->def;
    return std::fabs(a.x - b.x) < 0.5f && std::fabs(a.y - b.y) < 0.5f && std::fabs(a.w - b.w) < 0.5f && std::fabs(a.h - b.h) < 0.5f &&
           std::fabs(place->scale - 1.0f) < 0.001f;
}

auto SetPanelLogical(const char* id, float x, float y, float w, float h, bool asDefault) -> bool
{
    if (!gBuilt || id == nullptr)
        return false;
    const edit::PanelSpec* spec = U().layout.Spec(id);
    if (spec == nullptr)
        return false;
    x = std::floor(x);
    y = std::floor(y);
    w = std::clamp(w, spec->minW, spec->maxW);
    h = std::clamp(h, spec->minH, spec->maxH);
    if (asDefault)
    {
        edit::PanelSpec next = *spec;
        next.def = RectL{x, y, w, h};
        U().layout.Register(next);
        spec = U().layout.Spec(id);
    }
    edit::Placement& place = U().layout.Get(id);
    place.r = RectL{x, y, w, h};
    if (spec != nullptr)
        place.r.w = std::clamp(place.r.w, spec->minW, spec->maxW), place.r.h = std::clamp(place.r.h, spec->minH, spec->maxH);
    U().layout.dirty_ = true;
    return true;
}

void Arrange(arrange::Arrangement arrangement)
{
    gArrange = arrangement;
}

auto TakeArrangeNote() -> std::string
{
    if (gArrangeNote.empty() && !gScaleNotes.empty())
    {
        std::string note = std::move(gScaleNotes.front());
        gScaleNotes.erase(gScaleNotes.begin());
        return note;
    }
    return std::exchange(gArrangeNote, std::string());
}

auto LivePanel(const char* id, Rect& r, float screenScale, float sizeMul, bool shown) -> bool
{
    if (!gBuilt || id == nullptr || r.w < 1.0f || r.h < 1.0f || screenScale <= 0.0f || sizeMul <= 0.0f)
        return false;
    edit::Layout& layout        = U().layout;
    const edit::PanelSpec* spec = layout.Spec(id);
    if (spec == nullptr)
        return false;
    const bool moved     = layout.Moved(id); // from the last default, so before it changes
    edit::PanelSpec next = *spec;
    next.def             = dockgeo::ToPlace<RectL>(r, screenScale, sizeMul);
    next.flags           = shown ? next.flags & ~static_cast<uint32_t>(edit::kHidden) : next.flags | edit::kHidden;
    layout.Register(next);
    edit::Placement& place = layout.Get(id);
    if (!moved)
    {
        place.r = next.def, place.scale = 1.0f;
        return false;
    }
    if (!shown)
        return false;
    r = dockgeo::FromPlace(place.r, r, screenScale, sizeMul);
    return true;
}

auto FollowPanel(const char* id, Rect& r, float screenScale, bool shown) -> bool
{
    if (!gBuilt || id == nullptr || r.w < 1.0f || r.h < 1.0f || screenScale <= 0.0f)
        return false;
    edit::Layout& layout        = U().layout;
    const edit::PanelSpec* spec = layout.Spec(id);
    if (spec == nullptr)
        return false;
    const bool moved       = shown && layout.Moved(id);
    const RectL placed     = layout.Get(id).r;
    edit::PanelSpec next   = *spec;
    next.def               = moved ? placed : dockgeo::ToPlace<RectL>(r, screenScale, 1.0f);
    next.flags             = shown ? next.flags & ~static_cast<uint32_t>(edit::kHidden) : next.flags | edit::kHidden;
    layout.Register(next);
    edit::Placement& place = layout.Get(id);
    place.r = next.def, place.scale = 1.0f; // never left moved: the module's place is the one saved
    if (!moved)
        return false;
    r = dockgeo::FromPlace(placed, r, screenScale, 1.0f);
    return true;
}

auto DockScales() -> dockarrange::Scales
{
    dockarrange::Scales s;
    if (!gBuilt || !gSeeded)
        return s;
    const edit::Layout& layout = U().layout;
    const auto own = [&](const char* id) { return layout.Moved(id) ? 1.0f : layout.PanelScale(id); };
    s.minimap = own("minimap"), s.dps = own("dock_dmg"), s.party = own("party"), s.gear = own("gear");
    return s;
}

auto EdgeInset(float screenScale) -> float
{
    return std::floor((ember::T().margin + ember::T().padding) * screenScale);
}

auto DrawScale(const char* id, float screenScale) -> float
{
    const float screen = screenScale > 0.0f ? screenScale : 1.0f;
    if (!gBuilt)
        return screen;
    const float panel = id != nullptr ? U().layout.PanelScale(id) : 1.0f;
    return screen * access::UiScale() * panel;
}

// Ini x/y/width are the defaults for a new character. A saved session placement still wins after login.
void ApplyCastbarDefault(IConfigurationManager* cfg, const char* alias)
{
    if (cfg == nullptr || U().layout.Spec("castbar") == nullptr)
        return;
    edit::PanelSpec next = *U().layout.Spec("castbar");
    const char* xs = cfg->GetString(alias, "castbar", "x");
    const char* ys = cfg->GetString(alias, "castbar", "y");
    const char* ws = cfg->GetString(alias, "castbar", "width");
    float x = 800.0f, y = 653.0f, w = 320.0f;
    if (xs != nullptr && xs[0] != '\0')
        x = static_cast<float>(std::atof(xs));
    if (ys != nullptr && ys[0] != '\0')
        y = static_cast<float>(std::atof(ys));
    if (ws != nullptr && ws[0] != '\0')
    {
        const float v = static_cast<float>(std::atof(ws));
        // 260 was the old bar's default width. A new character gets 320 unless they picked another width.
        if (v >= 160.0f && v <= 640.0f && std::fabs(v - 260.0f) > 0.5f)
            w = v;
    }
    next.def = RectL{std::floor(x), std::floor(y), w, 40.0f};
    const bool stillDefault = PanelAtDefault("castbar");
    U().layout.Register(next);
    if (stillDefault)
    {
        edit::Placement& place = U().layout.Get("castbar");
        place.r = next.def;
        place.scale = 1.0f;
    }
}

void OnChatLine(const char* text)
{
    if (text == nullptr)
        return;
    if (const fishresult::Miss miss = fishresult::Classify(text); miss != fishresult::Miss::None)
        U().alerts.OnFishMiss(fishresult::Why(miss)); // Push drops it when banners or this category are off
}

void SettingsHooks(std::function<void(const std::string& page)> open, std::function<bool()> isOpen)
{
    U().openSettings = std::move(open);
    U().settingsOpen = std::move(isOpen);
}

void PanelSwitches(std::function<int(const std::string& id)> shown, std::function<void(const std::string& id, bool on)> setShown)
{
    U().editor.shown = std::move(shown);
    U().editor.setShown = std::move(setShown);
}

void Install(IAshitaCore* core, IConfigurationManager* cfg, const char* alias)
{
    if (core == nullptr)
        return;
    gCore = core;
    if (!gBuilt)
    {
        U().RegisterDefaultPanels();
        ApplyCastbarDefault(cfg, alias);
        U().Init(&rail::Get(), [](const std::string& id, ImVec2& a, ImVec2& b) {
            const rail::Placement place = rail::Get().GetPlacement(id, 1600.0f);
            if (!place.known || !place.visible)
                return false;
            a = place.a;
            b = place.b;
            return true;
        });
        U().onDockLayout = [](DockLayout layout) { UseDockLayout(layout); };
        gBuilt = true;
    }
    U().LoadGlobal([&](const char* key) { return ReadKey(cfg, alias, key); });
    style::SetTextScaleFn(&access::TextScale);
    craft::SetCraftDoneFn([](int made) { U().alerts.OnCraftDone(made, "done"); });
    if (!gReady)
        usab_ashita::Install(core, &U());
    gReady = true;
}

void Uninstall(IAshitaCore* core)
{
    if (!gReady)
        return;
    usab_ashita::Uninstall(core);
    craft::SetCraftDoneFn(nullptr);
    style::SetTextScaleFn(nullptr);
    gReady = false;
    gCore = nullptr;
}

void Save(IConfigurationManager* cfg, const char* alias)
{
    if (!gReady)
        return;
    U().SaveGlobal([&](const char* key, const std::string& value) { WriteKey(cfg, alias, key, value); });
}

void BeforeFrame(Context& ctx, IGuiManager* gui, bool hudVisible, double now)
{
    if (!gReady)
        return;
    if (gui != nullptr)
        style::SetGui(gui);
    LoadTextures(ctx);
    // Each frame, as the dock theme can change.
    GetTextures().tourPicture = ember::T().partyScene ? static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(ember::Tex(ctx, "party_art"))) : 0;
    if (!gSeeded)
        Seed(ctx);
    else if (CurrentDockLayout() != gSeededDock) // another dock layout: its own places
    {
        gSeededDock = CurrentDockLayout();
        U().LeaveDock();
        Restock(ctx);
        U().EnterDock(gSeededDock);
        ctx.MarkDirty(); // loading a saved layout can change the setting
    }
    else
        Restock(ctx);
    NoteScales(ctx);
    if (gArrange && (!ctx.layout.panels || UnscaleForArrange()))
    {
        ApplyArrangement(ctx, *gArrange);
        gArrange.reset();
        gArrangeRemembered = false;
    }
    gIn = MakeInput(ctx, gui, now);
    usab_ashita::Frame(gCore, gIn, gCtx, hudVisible);
    if (!hudVisible)
        ShowPointer(gui, false); // Draw, which shows it, doesn't run
    if (hudVisible && gui != nullptr)
        rail::Begin(ctx, gui);
    U().Update(gIn);
    Push(ctx);
}

void Draw(Context& ctx, IGuiManager* gui)
{
    if (!gReady || gui == nullptr)
        return;
    const float w = gIn.screenW > 1.0f ? gIn.screenW : 1920.0f;
    const float h = gIn.screenH > 1.0f ? gIn.screenH : 1080.0f;
    gui->SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    gui->SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoBackground |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;
    if (!gui->Begin("##fpui_usab", nullptr, flags))
    {
        gui->End();
        return;
    }
    Pen pen;
    pen.gui = gui;
    pen.ctx = &ctx;
    U().Draw(&pen, gIn);
    gui->End();
    if (U().WantsMouse(gIn))
        gui->SetNextFrameWantCaptureMouse(true);
    ShowPointer(gui, U().editor.Active() || U().tour.Active());
}

void OnPacket(const packets::Packet& in, double now)
{
    if (!gReady)
        return;
    usab_ashita::OnIncomingPacket(in, now, gCtx);
}

auto Handles(const std::string& sub) -> bool
{
    return Usability::Handles(sub);
}

auto Command(const std::string& sub, const std::string& args, bool* globalChanged) -> std::vector<std::string>
{
    if (!gReady)
        return {};
    gScaleAsked = sub == "scale";
    return U().Command(sub, args, gCtx, globalChanged);
}

auto AlertUpdate(const std::string& latest, const std::string& have) -> bool
{
    if (!gReady)
        return false;
    U().alerts.OnUpdate(latest, have); // Push drops it when banners or this category are off
    return true;
}

void RenderAlertsSettings(::farplaneui::Context& ctx, IGuiManager* gui)
{
    if (gui == nullptr)
        return;
    if (!gReady)
    {
        gui->TextDisabled("Alerts are not loaded yet.");
        return;
    }
    alerts::Settings& s = U().alerts.settings;
    cfg::Grid g(gui, ctx);
    bool ch = false;
    g.Section("Banners");
    ch |= g.Toggle("Banners", "Party deaths, debuffs on you, rare loot, tells, Craft All, and new FarplaneUI versions.", s.enabled);
    int place = s.pos == alerts::Pos::Centre ? 1 : 0;
    static const char* kPlace[] = {"Top", "Centre"};
    if (g.Choice("Position", "Top sits near the top of the screen. Centre is about 30% down. Drag the banner in /fpui edit to move that spot.", place, kPlace, 2))
    {
        s.pos = place == 1 ? alerts::Pos::Centre : alerts::Pos::Top;
        ch = true;
    }
    ch |= g.Slider("Minimum time", "No banner leaves before this, even when the next one replaces it.", s.minShow, 1.0f, 6.0f, "%.1f s");
    ch |= g.Toggle("Esc closes it", "While a banner is up, Esc dismisses it. Otherwise Esc goes to the game.", s.escDismiss);
    ch |= g.Toggle("Show the queue", "Up to two waiting banners sit under the one on screen.", s.queuePills);

    struct Row
    {
        alerts::Cat cat;
        const char* section;
        const char* show;
        const char* showDesc;
        const char* sound;
        const char* soundDesc;
        const char* time;
        const char* sample;
    };
    static const Row kRows[] = {
        {alerts::Cat::Ko, "Party death", "Party death", "A party member in your zone dies. Zoning is not a death. The banner names them. It does not fire for you.",
            "Death sound", "Play sounds\\usability\\alert_critical.wav.", "Death time", "Sample death banner"},
        {alerts::Cat::Debuff, "Debuffs on you", "Debuffs on you", "Sleep, poison, paralysis, blind, silence, petrify, charm, curse, plague, and the other watched statuses.",
            "Debuff sound", "Play sounds\\usability\\alert_high.wav.", "Debuff time", "Sample debuff banner"},
        {alerts::Cat::Loot, "Rare loot", "Rare or EX loot", "A Rare or EX item enters the treasure pool.",
            "Loot sound", "Play sounds\\usability\\alert_loot.wav.", "Loot time", "Sample loot banner"},
        {alerts::Cat::Tell, "Tells", "Tells", "Someone sends you a tell.",
            "Tell sound", "Play sounds\\usability\\alert_tell.wav.", "Tell time", "Sample tell banner"},
        {alerts::Cat::Craft, "Craft", "Craft finished", "Craft All finishes or stops.",
            "Craft sound", "Play sounds\\usability\\alert_craft.wav.", "Craft time", "Sample craft banner"},
        {alerts::Cat::Update, "FarplaneUI update", "New version", "A newer FarplaneUI is out. Once per version; the chat line still says it each session.",
            "Update sound", "Play sounds\\usability\\alert_normal.wav.", "Update time", "Sample update banner"},
        {alerts::Cat::Fishing, "Fishing", "No catch", "A cast comes back empty: nothing bit, the fish got away, or your line or rod broke. Not when you "
            "reel in on purpose.", "Fishing sound", "Play sounds\\usability\\alert_normal.wav.", "Fishing time", "Sample fishing banner"},
    };
    for (const Row& row : kRows)
    {
        g.Section(row.section);
        alerts::CatCfg& k = s.cat[static_cast<int>(row.cat)];
        ch |= g.Toggle(row.show, row.showDesc, k.on);
        ch |= g.Toggle(row.sound, row.soundDesc, k.sound);
        int sec = static_cast<int>(std::lround(k.duration));
        if (g.Slider(row.time, "Seconds this banner stays. It still waits out the minimum time above.", sec, 1, 15, "%d s"))
        {
            k.duration = static_cast<float>(sec);
            ch = true;
        }
        if (g.Button(row.sample, "Show this banner once, even when it is turned off.", "Preview"))
            U().alerts.Preview(row.cat);
    }
    if (ch)
        ctx.MarkDirty();
}

} // namespace farplaneui::ember::usab::host
