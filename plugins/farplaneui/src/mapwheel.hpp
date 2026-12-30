#pragma once

// The minimap's Ctrl + mouse wheel: how many notches to zoom by this frame. Header only, no Ashita types
// (tools/test_mapwheel.cpp).

#include <cstdint>

namespace farplaneui::mapwheel
{
    // How long after a notch from the mouse hook the GUI's copy of it may still arrive (ImGui can hold an input
    // event back for a frame or two).
    constexpr uint32_t kSameNotchMs = 250;

    // The hook is Ashita's mouse callback, the GUI is ImGui's own wheel. Ashita calls the hook for every wheel turn.
    // Tsunagi gives a turn over a FarplaneUI window to the GUI alone, so the hook never hears it. Where both hear the
    // same turn, only the hook's counts.
    constexpr auto Notches(float hook, float gui, uint32_t msSinceHook) -> float { return hook != 0.0f ? hook : msSinceHook < kSameNotchMs ? 0.0f : gui; }
} // namespace farplaneui::mapwheel
