// usability/src/ember_usability.h
// Facade for the usability pack (items 3-8). The plugin owns ONE `Usability` next to its rail::Manager and:
//   Init(&rail, railRect)                         once, after the rail panels are registered
//   LoadGlobal(get) / SaveGlobal(set)             [ember_dock.usability] keys in theme_ember_dock.ini
//   Update(in)                                    every frame, before panels draw (after rail.Update)
//   panels draw using layout.PxMin/PxMax (or rail placements)
//   Draw(dl, in)                                  every frame, AFTER rail.Draw (top of z-order)
//   WantsMouse(in)                                OR into the existing Q4 mouse capture
//   OnEscKey()                                    from the keyboard hook (ember_usability_ashita.cpp)
//   Command(sub, args, ctx)                       for /fpui edit|layout|palette|scale|font|display|alerts|help|tour|esc|session
//   OnLogin / OnZoneOut / OnZoneIn / OnUnload     from packets 0x00A / 0x00B and plugin Release
// See usability/USABILITY.md and WIRING.md "Usability pack".
#pragma once

#include "dock_places.hpp"
#include "ember_access.h"
#include "ember_alerts.h"
#include "ember_edit.h"
#include "ember_help.h"
#include "ember_profiles.h"
#include "ember_session.h"

#include <array>

namespace farplaneui::ember::usab {

class Usability {
public:
    Usability();

    edit::Layout        layout;
    edit::Editor        editor{ layout, nullptr };
    profiles::Store     profiles;
    access::Panel       display;
    alerts::Center      alerts;
    help::Tour          tour;
    help::Overlay       helpOverlay;
    session::EscStack   esc;
    session::Memory     memory;
    bool                autoTour = true;          // the welcome tour on a character's first load, what's new after an update
    // Settings, for the tour's "Show me": open it at a page (a module name, or "@theme"), and whether it is open.
    std::function<void(const std::string& page)> openSettings;
    std::function<bool()>                         settingsOpen;
    bool StartWhatsNew(bool always);             // false: nothing new since this character last looked (and not always)

    void Init(rail::Manager* rail, std::function<bool(const std::string&, ImVec2&, ImVec2&)> railRect);
    void RegisterDefaultPanels();                // dock modules, top strip, clock, alert anchor, rail panels

    // Each dock layout has its own places (dock_places.hpp). `layout` holds the ones of the dock layout in use.
    // To change it: LeaveDock (keeps this one's places, every panel at its default), register the new defaults, EnterDock.
    void LeaveDock();
    void EnterDock(DockLayout dock);
    void StartDock(DockLayout dock) { dock_ = dock; }   // the first one, before any places are loaded
    std::function<void(DockLayout)> onDockLayout;       // a saved layout was loaded that is for this dock layout: change to it

    void Update(const Input& in);
    void Draw(Pen* dl, const Input& in);
    bool WantsMouse(const Input& in) const;
    bool WantsEsc() const { return esc.WouldHandle(); }
    bool OnEscKey() { return esc.Handle(); }

    std::vector<std::string> Command(const std::string& sub, const std::string& args, const profiles::Context& ctx, bool* globalChanged = nullptr);
    static bool Handles(const std::string& sub);

    void SaveGlobal(const Setter& set) const;
    void LoadGlobal(const Getter& get);

    void OnLogin(const session::CharKey& c, double now);
    void OnZoneOut(double now) { memory.OnZoneOut(now); SaveProfiles(); }
    void OnZoneIn(double now, const profiles::Context& ctx) { memory.OnZoneIn(now); profiles.OnZoneChange(ctx); }
    void OnJobChange(const profiles::Context& ctx) { profiles.OnJobChange(ctx); }
    void OnUnload() { memory.OnUnload(); SaveProfiles(); }

    // Per-character layouts file: <baseDir><Folder>\layouts.ini (next to session.ini).
    std::string ProfilesPath() const;
    bool LoadProfiles();
    bool SaveProfiles() const;

private:
    rail::Manager* rail_ = nullptr;
    std::function<bool(const std::string&, ImVec2&, ImVec2&)> railRect_;
    double now_ = 0.0;
    int    tourSeen_ = 0;                        // per character: the version whose notes it last saw (whatsnew.hpp)
    std::vector<help::Step> welcome_;
    std::function<void()> ShowPage(const char* page);
    float  lastScale_ = 1.f;
    DockLayout dock_ = DockLayout::Ember;         // the one `layout` holds the places of
    std::array<Kv, kDockLayouts> places_;        // the others' places, as layout.Save writes them
    void CaptureLayout(Kv& out) const;           // layout + its dock layout + rail (profiles)
    void CaptureAllLayouts(Kv& out) const;       // the same + the other dock layouts' places
    void LoadPlaces(const Kv& in);
    void ApplyLayout(const Kv& in);
    void CaptureSession(Kv& out) const;          // layout + rail + active layout + tour_done + display
    void ApplySession(const Kv& in);
    Kv   displayDefaults_;                       // [ember_dock.display] captured at LoadGlobal; fallback for new characters
};

} // namespace farplaneui::ember::usab
