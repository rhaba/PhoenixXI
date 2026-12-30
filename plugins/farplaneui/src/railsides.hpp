#pragma once

// Which edge each side-rail tab starts on, and how a side saved before that changed is read. Header only, no Ashita
// types (tools/test_railsides.cpp).
//
// Up to 3.34 the Treasure Pool and DPS Meter tabs started on the left, and every tab's side was saved as
// "<id>.side" whether the player had moved it or not. Since then every tab starts on the right and the side is saved
// as "<id>.edge". An old "left" for those two is their old default, not a choice, so it is not kept; any other old
// side is the player's own.

#include <string_view>

namespace farplaneui::ember::rail::sides
{
    // The tabs whose default was the left edge up to 3.34.
    constexpr auto WasLeftByDefault(std::string_view id) -> bool { return id == "loot" || id == "dps"; }

    // True when an old "<id>.side" (and its order) is the player's choice, to keep.
    constexpr auto KeepOldSide(std::string_view id, std::string_view side) -> bool { return !(WasLeftByDefault(id) && side == "left"); }

    // The edit-mode grip above a rail's tabs: the top it may slide to, in 1080p px, given the room above the dock.
    // Never off the top of the screen, and always room for one tab below it.
    constexpr auto ClampTop(float top, float bottomLimit, float tabH) -> float
    {
        constexpr float kMinTop = 8.0f;
        const float maxTop      = bottomLimit - tabH > kMinTop ? bottomLimit - tabH : kMinTop;
        return top < kMinTop ? kMinTop : top > maxTop ? maxTop : top;
    }

    // A box on screen, px: a rail tab's, or one of the game's windows'.
    struct Box { float x0, y0, x1, y1; };
    constexpr auto Overlaps(const Box& a, const Box& b) -> bool { return a.x0 < b.x1 && a.x1 > b.x0 && a.y0 < b.y1 && a.y1 > b.y0; }

    // A tab makes way for the game's menu under it: ImGui draws over the game's windows, so the tab would cover the menu's
    // edge and take its clicks. A tab whose panel is open stays, to close it by; so does every tab while they are being moved.
    constexpr auto TabMakesWay(bool underMenu, bool panelOpen, bool moving) -> bool { return underMenu && !panelOpen && !moving; }

    // A pinned panel's place (logical px) after a drag: at least `keep` of it stays on screen each way, so it can always
    // be dragged back. w is the panel's width; screenW/H are logical.
    struct Pin { float x, y; };
    constexpr auto ClampPin(Pin p, float w, float screenW, float screenH, float keep = 48.0f) -> Pin
    {
        const auto clamp = [](float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; };
        return Pin{clamp(p.x, keep - w, screenW - keep), clamp(p.y, 0.0f, screenH - keep)};
    }
} // namespace farplaneui::ember::rail::sides
