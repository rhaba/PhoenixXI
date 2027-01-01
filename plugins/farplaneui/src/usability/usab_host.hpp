// Frame glue for the usability pack. The plugin calls these from Load, Present, commands, and packets.
#pragma once

#include "module.hpp"
#include "../arrangement.hpp"

#include <Ashita.h>

#include <functional>
#include <string>
#include <vector>

namespace farplaneui::ember::usab::host {

void Install(IAshitaCore* core, IConfigurationManager* cfg, const char* alias);
// A chat line as the game shows it, for the alerts that read the game's own lines (a fishing cast that came back empty).
void OnChatLine(const char* text);
// The eye on a panel's label in /fpui edit (panelswitch.hpp). shown: 1 on, 0 hidden, -1 no switch for that panel.
// Settings, for the tour's "Show me": open it at a page (a module name, or "@theme"), and whether it is open.
void SettingsHooks(std::function<void(const std::string& page)> open, std::function<bool()> isOpen);
void PanelSwitches(std::function<int(const std::string& id)> shown, std::function<void(const std::string& id, bool on)> setShown);
void Uninstall(IAshitaCore* core);
void Save(IConfigurationManager* cfg, const char* alias);
// Seed, login, and rail update. hudVisible is false while the GUI is hidden: session still runs, the rail does not.
void BeforeFrame(::farplaneui::Context& ctx, IGuiManager* gui, bool hudVisible, double now);
void Draw(::farplaneui::Context& ctx, IGuiManager* gui);
void OnPacket(const packets::Packet& in, double now);
auto Handles(const std::string& sub) -> bool;
auto Command(const std::string& sub, const std::string& args, bool* globalChanged = nullptr) -> std::vector<std::string>;
// /fpui settings page. Party death and the other banners. Changes are saved with the rest of the window.
void RenderAlertsSettings(::farplaneui::Context& ctx, IGuiManager* gui);
// The "new version" banner. False while alerts are not loaded yet (try again later); true once queued or turned off.
auto AlertUpdate(const std::string& latest, const std::string& have) -> bool;

// Edit-layout rect for one registered panel, in 1080p logical pixels.
// False when that panel is not registered yet.
auto PanelLogical(const char* id, float& x, float& y, float& w, float& h) -> bool;
// Same rect in screen pixels: floor(logical * screenH/1080), size also times the UI scale.
auto PanelPx(const char* id, float screenScale, float& x, float& y, float& w, float& h) -> bool;
// True when this character has not moved the panel off its default.
auto PanelAtDefault(const char* id) -> bool;
// Writes the placement and marks the per-character session dirty. asDefault also updates the reset rect.
auto SetPanelLogical(const char* id, float x, float y, float w, float h, bool asDefault) -> bool;
// A panel whose default place the layout works out each frame (edit::kLiveDefault): `r` is that place in screen px, and
// becomes the player's when they moved it (`sizeMul` the UI scale its width has in it; its height stays). `shown` puts it in
// the editor. True when `r` is the player's place.
auto LivePanel(const char* id, ::farplaneui::Rect& r, float screenScale, float sizeMul, bool shown) -> bool;
// A panel whose place its module keeps (the Timers groups, with their own ini, sliders and drag handles): the editor
// shows it at `r` (screen px) when `shown`, and a move there comes back in `r` and becomes its new default, so the
// module's own place stays the only one. True when `r` changed.
auto FollowPanel(const char* id, ::farplaneui::Rect& r, float screenScale, bool shown) -> bool;
// Moves the Panels layout's panels to a starting arrangement at the next frame, Undo-able in the editor.
void Arrange(arrange::Arrangement arrangement);
// What came of it, once, for the chat: empty when there is nothing new.
auto TakeArrangeNote() -> std::string;
// screenH/1080 times the global UI scale times this panel's scale. 1 when the panel is not registered.
// @2x art is for a result of 1.5 or more (1440p at scale 1 stays on @1x).
auto DrawScale(const char* id, float screenScale) -> float;
// The dock panels' own scales, for those still in their dock place: the dock is laid out for them.
auto DockScales() -> dockarrange::Scales;
// How far from the screen's edge a panel made larger stops, in pixels: where the contents of the dock end.
auto EdgeInset(float screenScale) -> float;

} // namespace farplaneui::ember::usab::host
