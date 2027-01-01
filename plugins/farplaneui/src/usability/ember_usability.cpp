// usability/src/ember_usability.cpp — see ember_usability.h
#include "ember_usability.h"

#include "../ember.hpp"
#include "../version.hpp"
#include "../whatsnew.hpp"
#include "../data/patchnotes.hpp"

#include <cctype>
#include <cmath>
#include <iterator>

namespace farplaneui::ember::usab {

Usability::Usability()
    : profiles([this](Kv& k) { CaptureLayout(k); }, [this](Kv& k) { CaptureAllLayouts(k); }, [this](const Kv& k) { ApplyLayout(k); }) {}

void Usability::RegisterDefaultPanels() {
    using namespace edit;
    // Defaults = today's hard-coded 1080p positions (measured from the 1440p capture / (4/3)). VERIFY against the
    // dock code: replace each with the value the module currently computes, so "Reset" means "as it is now".
    layout.Register({ "chat",     "CHAT",       UIcon::Tell,     { 20, 889, 683, 170 }, 300, 100, 1200, 600, kMove | kResize | kDockSlot | kScalesInside, 0 });
    layout.Register({ "minimap",  "MINIMAP",    UIcon::Zone,     { 718, 890, 168, 167 }, 120, 120, 400, 400, kMove | kResize | kDockSlot, 1 });
    layout.Register({ "dock_dmg", "DMG (DOCK)", UIcon::Sword,    { 890, 889, 220, 169 }, 160, 100, 600, 400, kMove | kResizeW | kDockSlot, 2 });
    layout.Register({ "party",    "PARTY",      UIcon::User,     { 1114, 889, 623, 169 }, 360, 169, 1200, 400, kMove | kResizeW | kDockSlot, 3 });   // minH keeps 6 rows (PARTY_FIX)
    layout.Register({ "gear",     "EQUIPMENT",  UIcon::Layers,   { 1747, 889, 164, 170 }, 140, 140, 300, 300, kMove | kDockSlot, 4 });
    // Stock 1080p rect. PlaceTopPills keeps the centered row while the saved rect still matches this.
    layout.Register({ "target",   "TARGET",     UIcon::Pin,      { 243, 784, 575, 46 }, 320, 36, 900, 80, kMove | kResizeW });
    // Player cast bar under the character. 800,653 is the top-left of a 320x40 bar centred on 1920x1080.
    // Stock 1080p rect. The live default is derived from the pill row; this value means "not moved".
    layout.Register({ "castbar",  "CAST BAR",   UIcon::Sword,    { 800, 653, 320, 40 }, 160, 40, 640, 40, kMove | kResizeW });
    layout.Register({ "alerts",   "ALERT BANNER", UIcon::Bell,   { 700, 96, 520, 48 }, 360, 40, 560, 56, kMove | kNoScale });
    // The open game menu's title and help: where the game has its own, but under the player's status icons.
    layout.Register({ "menuhelp", "MENU HELP",  UIcon::Bookmark, { 16, 48, 900, 34 }, 300, 34, 1600, 34, kMove | kResizeW });
    layout.Register({ "network",  "NETWORK",    UIcon::Auto,     { 1727, 12, 177, 28 }, 177, 28, 177, 28, kMove });
    // Where the layout puts them each frame unless moved (host::LivePanel). Their height stays the row's or the party's.
    layout.Register({ "resting",  "RESTING",    UIcon::Auto,     { 0, 0, 210, 46 }, 120, 30, 600, 80, kMove | kResizeW | kNoScale | kLiveDefault });
    layout.Register({ "xp",       "XP",         UIcon::Flag,     { 0, 0, 450, 46 }, 160, 30, 900, 80, kMove | kResizeW | kNoScale | kLiveDefault });
    // Your own line of the party's status icons, apart from the party: the Panels layout only.
    layout.Register({ "self_fx",  "YOUR STATUS ICONS", UIcon::Debuff, { 0, 0, 160, 38 }, 40, 10, 900, 200, kMove | kResizeW | kNoScale | kLiveDefault | kHidden });
    // The Timers groups: their module keeps the place (host::FollowPanel), the editor only moves it.
    layout.Register({ "timers_recast",   "TIMERS: YOUR RECASTS",    UIcon::Auto, { 0, 0, 280, 221 }, 10, 10, 4000, 4000, kMove | kNoScale | kLiveDefault | kHidden });
    layout.Register({ "timers_party",    "TIMERS: PARTY ABILITIES", UIcon::User, { 0, 0, 280, 265 }, 10, 10, 4000, 4000, kMove | kNoScale | kLiveDefault | kHidden });
    layout.Register({ "timers_buffs",    "TIMERS: PARTY BUFFS",     UIcon::Auto, { 0, 0, 280, 354 }, 10, 10, 4000, 4000, kMove | kNoScale | kLiveDefault | kHidden });
    layout.Register({ "timers_respawns", "TIMERS: RESPAWNS",        UIcon::Flag, { 0, 0, 280, 177 }, 10, 10, 4000, 4000, kMove | kNoScale | kLiveDefault | kHidden });
    // rail pop-outs: width only (rail::Manager places them)
    layout.Register({ "loot",    "TREASURE POOL", UIcon::Loot,   { 0, 0, 360, 0 }, 220, 0, 900, 4000, kRailPanel });
    layout.Register({ "dps",     "DPS METER",     UIcon::Sword,  { 0, 0, 420, 0 }, 220, 0, 900, 4000, kRailPanel });
    layout.Register({ "tracker", "TRACKER",       UIcon::Pin,    { 0, 0, 450, 0 }, 220, 0, 900, 4000, kRailPanel });
    layout.Register({ "quests",  "QUESTS",        UIcon::Flag,   { 0, 0, 300, 0 }, 220, 0, 900, 4000, kRailPanel });
    layout.Register({ "craft",   "CRAFT GUIDE",   UIcon::Bookmark, { 0, 0, 440, 0 }, 220, 0, 900, 4000, kRailPanel });
    for (auto& s : layout.Specs()) layout.Get(s.id);
}

namespace {
// This version's patch notes (data/patchnotes.hpp, from CHANGELOG.md) for a tour card's list: "#Added", then its notes.
std::vector<std::string> PatchNotes() {
    std::vector<std::string> out; std::string heading;
    for (const patchnotes::Line& l : patchnotes::kLines) {
        if (heading != l.heading) out.push_back(std::string("#") + (heading = l.heading));
        out.push_back(l.text);
    }
    return out;
}
std::string FirstWord(const std::string& args) { const auto a = Split(args); return a.empty() ? std::string() : Lower(a[0]); }
} // namespace

void Usability::Init(rail::Manager* rail, std::function<bool(const std::string&, ImVec2&, ImVec2&)> railRect) {
    rail_ = rail; railRect_ = std::move(railRect);
    editor.SetRail(rail_);
    editor.railRect = railRect_;
    editor.onOpenDisplay = [this] { display.Toggle(); };
    editor.onOpenLayouts = [this] { profiles.popover = !profiles.popover; };
    editor.onDone        = [this] { memory.MarkDirty(now_); };
    profiles.onLoaded    = [this](const std::string& n, size_t panels) {
        std::string up = n; for (auto& c : up) c = (char)std::toupper((unsigned char)c);
        alerts.Push(alerts::Cat::Craft, "LAYOUT  .  " + up, std::to_string(panels) + " panels placed  .  /fpui layout undo", "layout");   // Normal priority toast
        memory.MarkDirty(now_);
        SaveProfiles();       // auto-switch / popover loads change "active"
    };
    memory.capture = [this](Kv& k) { CaptureSession(k); };
    memory.apply   = [this](const Kv& k) { ApplySession(k); };

    // Esc order (lower = first). Rail panels last, newest first.
    esc.Add("popover:layouts", 10, [this] { return profiles.popover; },  [this] { return profiles.OnEsc(); });
    esc.Add("card:display",    10, [this] { return display.Open(); },    [this] { return display.OnEsc(); });
    esc.Add("help",            20, [this] { return helpOverlay.Active(); }, [this] { return helpOverlay.OnEsc(); });
    esc.Add("tour",            20, [this] { return tour.Active(); },     [this] { return tour.OnEsc(); });
    esc.Add("edit",            30, [this] { return editor.Active(); },   [this] { return editor.OnEsc(); });
    esc.Add("alert",           40, [this] { return alerts.settings.escDismiss && alerts.Showing(); }, [this] { return alerts.Dismiss(); });
    esc.Add("rail",            50, [this] { return rail_ && !rail_->NewestOpen().empty(); },
                                   [this] { if (!rail_) return false; const std::string id = rail_->NewestOpen(); if (id.empty()) return false; rail_->Close(id); return true; });

    // Tour steps (tour_help.png). Targets are live rects; a hidden target skips its step.
    using A = help::Step::Anchor;
    welcome_ = {
        { "WELCOME TO FARPLANEUI", nullptr, A::None, nullptr },
        { "THE EDGE RAIL", "Your pop-outs live on the screen edges. Click a tab to slide its panel out. One panel per side; a second one swaps in.", A::Left,
          [this](ImVec2& a, ImVec2& b) { if (!rail_) return false; auto r = rail_->StripRect(rail::Side::Right); if (r.y1 <= r.y0) return false; a = ImVec2(r.x0, r.y0); b = ImVec2(r.x1, r.y1); return true; } },
        { "MOVE ANYTHING", "/fpui edit unlocks every panel: drag, resize, snap to the grid. Done saves it for this character.", A::Above,
          [this](ImVec2& a, ImVec2& b) { a = layout.PxMin("party", lastScale_); b = layout.PxMax("party", lastScale_, access::UiScale()); return b.x > a.x; } },
        { "ALERTS AND LAYOUTS", "Important events show here. Save layouts like party or crafting and switch with /fpui layout <name>.", A::Below,
          [this](ImVec2& a, ImVec2& b) { a = layout.PxMin("alerts", lastScale_); b = layout.PxMax("alerts", lastScale_); return true; } },
        { "MAKE IT YOURS", "The dock has seven looks (Brass, Crystal, Metalworks, Whitegate, Phoenix Winter, Flower field, Moonlit lake) and three layouts (Ember, Modern, Panels). Pick them in Settings > Theme & Layout.", A::None, nullptr, ShowPage("@theme") },
        { "ONLY WHAT YOU WANT", "Turn off any panel you don't need, like the gear grid, in Settings > Look & Layout > Panels. In /fpui edit, the eye on a panel's label does the same.", A::None, nullptr, ShowPage("panels") },
        { "ALL COMMANDS", "/fpui help opens the cheat sheet. Esc closes the top panel first, then the game menu.", A::None, nullptr },
    };
    static const std::string welcomeBody = std::string("A few quick tips, about a minute. Skip any time; /fpui tour shows it again. New in ") + patchnotes::kVersion + ":";
    welcome_.front().body = welcomeBody.c_str();
    welcome_.front().list = PatchNotes();
    tour.steps = welcome_;
    // Whichever tour ends, this character has seen this version's notes: the welcome covers the same ground.
    tour.onEnd = [this] { tourSeen_ = whatsnew::Code(kPluginVersion); memory.MarkDirty(now_); };
    tour.waiting = [this] { return settingsOpen && settingsOpen(); };
}


std::function<void()> Usability::ShowPage(const char* page) {
    const std::string p = page;
    return [this, p] { if (openSettings) openSettings(p); };
}
bool Usability::StartWhatsNew(bool always) {
    const int now = whatsnew::Code(kPluginVersion);
    auto notes = whatsnew::Since(always ? now - 1 : tourSeen_, now);
    if (always && notes.empty())   // /fpui tour new on a version with none: the newest there are
        for (const whatsnew::Note& n : whatsnew::kNotes) if (n.version == whatsnew::kNotes[std::size(whatsnew::kNotes) - 1].version) notes.push_back(&n);
    if (notes.empty()) return false;
    using A = help::Step::Anchor;
    std::vector<help::Step> steps;
    steps.push_back({ nullptr, "FarplaneUI was updated. Everything that changed is below; the next steps show the highlights. Skip any time; /fpui tour new shows it again.", A::None, nullptr });
    steps.front().list = PatchNotes();
    static std::string title; title = "WHAT'S NEW IN " + whatsnew::Label(now);   // the step keeps a pointer
    steps.front().title = title.c_str();
    for (const whatsnew::Note* n : notes)
        steps.push_back({ n->title, n->body, A::None, nullptr, n->page ? ShowPage(n->page) : std::function<void()>() });
    tour.steps = std::move(steps);
    tour.Start();
    return true;
}

void Usability::CaptureLayout(Kv& out) const {
    layout.Save(KvSetter(out));
    out[dockplaces::kDockKey] = DockLayoutName(dock_);
    // Per-panel keys, and where the grip slid each rail's tabs; the rail's own settings (density, labels) are global.
    if (rail_) rail_->SaveConfig([&out](const char* k, const std::string& v) { const std::string s = k; if (s.rfind("rail.", 0) != 0 || s.rfind("rail.top.", 0) == 0) out[s] = v; });
}
void Usability::CaptureAllLayouts(Kv& out) const {
    CaptureLayout(out);
    for (const DockLayoutInfo& info : kDockLayoutInfo)
        if (info.layout != dock_) dockplaces::AddSet(out, info.layout, places_[static_cast<size_t>(info.layout)]);
}
namespace {
// The target was still 575 screen px wide at 1440p when edit mode saved it.
// Dividing that screen rect by 4/3 stored 390, 826, 432x46. That is the old bar, not a chosen spot.
// Put it back on the row. A drag after this still saves.
void DropBakedTarget(edit::Layout& layout) {
    const edit::Placement* p = layout.Find("target");
    if (p == nullptr)
        return;
    auto closeTo = [](float a, float b) { const float d = a - b; return (d < 0.f ? -d : d) < 1.f; };
    if (closeTo(p->r.x, 390.f) && closeTo(p->r.y, 826.f) && closeTo(p->r.w, 432.f) && closeTo(p->r.h, 46.f))
        layout.Reset("target");
}
} // namespace

namespace {
bool UiScaled() { return std::fabs(access::UiScale() - 1.f) > 0.001f; }
// What dockplaces::PlacesFor needs to sort out an old file. The defaults are those of the dock layout in use, laid out at the
// UI scale, which moves the panels' tops and not their bottoms. An old file's are for the dock at scale 1.
std::vector<dockplaces::Stock> DockStock(const edit::Layout& layout) {
    const auto& t = ember::T();
    const float ui = ember::On() ? access::UiScale() : 1.f, inner = t.dockH - t.margin - 2.f * t.padding;
    std::vector<dockplaces::Stock> stock;
    for (auto& s : layout.Specs()) {
        if (!(s.flags & edit::kDockSlot)) continue;
        const float bottom = s.def.y + s.def.h * ui;
        stock.push_back({ s.id, ember::On() ? bottom - inner : s.def.y, bottom });
    }
    return stock;
}
} // namespace

void Usability::LoadPlaces(const Kv& in) {
    layout.Load(KvGetter(in));
    DropBakedTarget(layout);
    layout.dirty_ = true;
}
void Usability::LeaveDock() {
    Kv& mine = places_[static_cast<size_t>(dock_)]; mine.clear();
    layout.Save(KvSetter(mine));
    layout.ResetAll();
}
void Usability::EnterDock(DockLayout dock) {
    dock_ = dock;
    LoadPlaces(places_[static_cast<size_t>(dock)]);
    editor.PlacesReplaced();
}

void Usability::ApplyLayout(const Kv& in) {
    if (rail_) rail_->LoadConfig(KvGetter(in));
    // Only Undo brings other dock layouts' places along. A saved layout leaves them alone.
    for (const DockLayoutInfo& info : kDockLayoutInfo)
        if (dockplaces::HasSet(in, info.layout)) places_[static_cast<size_t>(info.layout)] = dockplaces::Set(in, info.layout);
    // Undo is leaving this dock layout: what LeaveDock keeps must be its places from before, not the ones being undone.
    if (dockplaces::HasSet(in, dock_)) LoadPlaces(places_[static_cast<size_t>(dock_)]);
    // A layout saved by 3.34 or earlier names no dock layout: it goes to the one in use.
    DockLayout dock = dock_;
    const auto name = in.find(dockplaces::kDockKey);
    if (name != in.end() && !ParseDockLayout(name->second, dock)) return;
    const Kv places = dockplaces::PlacesFor(in, dock, dock_, DockStock(layout), UiScaled());
    if (dock == dock_) LoadPlaces(places);
    else places_[static_cast<size_t>(dock)] = places;   // EnterDock loads it, once the new layout's defaults are known
    if (name != in.end() && onDockLayout) onDockLayout(dock);
}
void Usability::CaptureSession(Kv& out) const {
    CaptureAllLayouts(out);
    out["layout.active"] = profiles.Active();
    out["tour_done"] = tour.done ? "1" : "0";
    out["tour_seen"] = std::to_string(tourSeen_);
    access::Save(KvSetter(out));                   // palette, shapes, uiScale, textScale (per character)
}
void Usability::ApplySession(const Kv& in) {
    // The dock layout is the plugin's setting, not the character's: take this character's places for the one in use.
    if (rail_) rail_->LoadConfig(KvGetter(in));
    const auto stock = DockStock(layout);          // before the character's own UI scale: the defaults are for the last one
    access::Load(KvGetter(displayDefaults_));      // start from the global display defaults
    access::Load(KvGetter(in));                    // overlay this character's display.* if present
    access::ClearDirty();
    for (const DockLayoutInfo& info : kDockLayoutInfo)
        places_[static_cast<size_t>(info.layout)] = dockplaces::PlacesFor(in, info.layout, dock_, stock, UiScaled());
    LoadPlaces(places_[static_cast<size_t>(dock_)]);
    auto t = in.find("tour_done"); tour.done = (t != in.end() && t->second == "1");  // missing = first load for this character
    auto s = in.find("tour_seen"); tourSeen_ = s == in.end() ? 0 : whatsnew::ParseSeen(s->second);   // missing = no notes seen yet
}

std::string Usability::ProfilesPath() const {
    const auto& c = memory.Char();
    return c.Valid() ? memory.baseDir + c.Folder() + "\\layouts.ini" : std::string();
}
bool Usability::LoadProfiles() {
    const std::string p = ProfilesPath(); if (p.empty()) return false;
    Kv kv; if (!session::ReadKv(p, kv)) return false;
    std::vector<std::string> keys; keys.reserve(kv.size());
    for (auto& e : kv) keys.push_back(e.first);
    profiles.LoadFile(KvGetter(kv), keys);
    return true;
}
bool Usability::SaveProfiles() const {
    const std::string p = ProfilesPath(); if (p.empty()) return false;
    Kv kv; profiles.SaveFile(KvSetter(kv));
    session::EnsureDir(memory.baseDir + memory.Char().Folder());
    return session::WriteKv(p, kv, "# FarplaneUI layouts for this character (/fpui layout). Safe to edit while logged out.");
}

void Usability::OnLogin(const session::CharKey& c, double now) {
    memory.OnLogin(c, now);
    LoadProfiles();
    if (!autoTour) return;
    if (!tour.done) { tour.steps = welcome_; tour.Start(); }
    else StartWhatsNew(false);
}

void Usability::Update(const Input& in) {
    now_ = in.now; lastScale_ = in.scale;
    esc.Update(in.now);
    if (editor.Active()) editor.Update(in);
    tour.Update(in);
    alerts.Update(in);
    if (layout.dirty_) { layout.dirty_ = false; memory.MarkDirty(in.now); }
    if (access::Dirty()) { access::ClearDirty(); memory.MarkDirty(in.now); }
    memory.Update(in.now);
}
void Usability::Draw(Pen* dl, const Input& in) {
    editor.Draw(dl, in);                       // above panels and the rail
    alerts.Draw(dl, in);                       // banners above edit mode, so the anchor can be seen while moving it
    display.Draw(dl, in, layout);
    profiles.DrawPopover(dl, in);
    tour.Draw(dl, in);
    helpOverlay.Draw(dl, in);                  // topmost
}
bool Usability::WantsMouse(const Input& in) const {
    return editor.WantsMouse() || helpOverlay.WantsMouse(in) || tour.WantsMouse(in) || display.WantsMouse(in) || profiles.WantsMouse(in) || alerts.WantsMouse(in);
}

bool Usability::Handles(const std::string& s) {
    static const char* subs[] = { "edit", "layout", "layouts", "palette", "scale", "font", "display", "alerts", "alert", "help", "tour", "esc", "session" };
    for (auto* x : subs) if (s == x) return true;
    return false;
}
std::vector<std::string> Usability::Command(const std::string& sub0, const std::string& args, const profiles::Context& ctx, bool* globalChanged) {
    const std::string sub = Lower(sub0); std::vector<std::string> out;
    auto one = [&](const std::string& s) { if (!s.empty()) out.push_back(s); };
    auto touch = [&] { if (globalChanged != nullptr) *globalChanged = true; };
    if (sub == "edit")                          { bool ch = false; one(editor.Command(args, &ch)); if (ch) touch(); }
    else if (sub == "layout" || sub == "layouts") { one(profiles.Command(args, ctx)); SaveProfiles(); }
    else if (sub == "palette")                  { one(access::CommandPalette(args)); memory.MarkDirty(now_); }
    else if (sub == "scale")                    { one(access::CommandScale(args, layout)); memory.MarkDirty(now_); }
    else if (sub == "font")                     { one(access::CommandFont(args)); memory.MarkDirty(now_); }
    else if (sub == "display")                  { display.Toggle(); one(display.Open() ? "display: open" : "display: closed"); }
    else if (sub == "alerts" || sub == "alert") { bool ch = false; one(alerts.Command(args, now_, &ch)); if (ch) touch(); }
    else if (sub == "help")                     out = help::CommandHelp(helpOverlay, args);
    else if (sub == "tour" && FirstWord(args) == "new") one(StartWhatsNew(true) ? "tour: what's new (Esc to skip)" : "tour: no notes for this version");
    else if (sub == "tour")                     { const std::string a = FirstWord(args); if (a.empty() || a == "restart" || a == "start") tour.steps = welcome_; one(help::CommandTour(tour, args)); }
    else if (sub == "esc") {
        const auto a = Split(Lower(args)); bool b;
        if (a.empty()) { if (!esc.Handle()) one("esc: nothing of ours is open"); }
        else if (a[0] == "list") one(esc.Describe());
        else if (ParseOnOff(a[0], b)) { esc.enabled = b; touch(); one(std::string("esc: ") + (b ? "on" : "off (Esc goes straight to the game)")); }
        else one("usage: /fpui esc [list|on|off]");
    }
    else if (sub == "session")                  { bool ch = false; one(memory.Command(args, &ch)); if (ch) touch(); }
    // Layout / display changes are saved by the session debounce; alert / edit / esc settings stay global.
    return out;
}

void Usability::SaveGlobal(const Setter& set) const {
    editor.SaveSettings(set); alerts.Save(set);
    // Write the stored global display defaults, not the live per-character values.
    for (const auto& kv : displayDefaults_) set(kv.first.c_str(), kv.second);
    if (displayDefaults_.empty()) access::Save(set);   // first run, before LoadGlobal
    set("esc.enabled", esc.enabled ? "1" : "0");
    set("session.enabled", memory.enabled ? "1" : "0");
    set("help.autoTour", autoTour ? "1" : "0");
}
void Usability::LoadGlobal(const Getter& get) {
    editor.LoadSettings(get); access::Load(get); alerts.Load(get); bool b;
    displayDefaults_.clear(); access::Save(KvSetter(displayDefaults_)); access::ClearDirty();
    if (const char* v = get("esc.enabled"))     if (ParseOnOff(v, b)) esc.enabled = b;
    if (const char* v = get("session.enabled")) if (ParseOnOff(v, b)) memory.enabled = b;
    if (const char* v = get("help.autoTour"))   if (ParseOnOff(v, b)) autoTour = b;
}

} // namespace farplaneui::ember::usab
