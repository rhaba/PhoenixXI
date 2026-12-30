/**
 * Farplane UI - takes over the names the game draws over players, NPCs and monsters (gamenames.cpp).
 *
 * One client code write, made only while the player has "Hide the game's nameplates" on: the relative target of
 * the client's call that draws one entity's name is pointed at a gate in this DLL. The gate notes what the game was about
 * to draw, for the nameplates to draw instead, and skips it; or, while the nameplates aren't drawing, passes it on to
 * where the call went before: the game's own routine, or Tsunagi's, which hooks the same call. Remove() puts that target
 * back.
 */
#ifndef FARPLANEUI_MODULES_GAMENAMES_HPP_INCLUDED
#define FARPLANEUI_MODULES_GAMENAMES_HPP_INCLUDED
#pragma once

#include "../headanchor.hpp"
#include "../host/host.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace farplaneui::gamenames
{
    // Most names one frame can hold. The game draws any past these itself, so nobody goes without one.
    constexpr size_t kMaxNames = 128;

    // A name the game was about to draw: whose, what it says, where and in which colours.
    struct Asked
    {
        uintptr_t actor{0};
        uint16_t index{0};      // the entity's, as host::Entity takes it
        float x{0}, y{0}, z{0}; // where the name goes, in the scene
        headanchor::Vec3 head;  // the top of the head, if hasHead
        bool hasHead{false};
        char text[37]{};        // the name with the game's icons around it (nameicons.hpp)
        uint32_t color{0};      // ARGB; 0x80 is the game's full brightness
        uint32_t iconColor{0};  // the linkshell's
        uint8_t times{0};       // asked for again since, without a Take
    };

    // Finds the call by two byte patterns that must each match once in FFXiMain.dll, checks that the call goes to code in
    // a loaded module, then retargets it. On failure nothing is written and `why` says what did not match.
    // `entities` is the client's table, which every name is checked against; it must outlive the gate.
    auto Install(host::Entity* entities, std::string& why) -> bool;
    // Puts the original call target back if it is still ours. If another hook was laid over ours since, this DLL is
    // pinned so the gate stays valid. Safe to call when not installed.
    void Remove(void);
    auto Installed(void) -> bool;
    // Names left to the game because their data wasn't what we take it for, since the plugin loaded.
    auto Refused(void) -> uint32_t;
    // The names the game asked for since the last call.
    void Take(std::vector<Asked>& out);
    // Whether the game's own are skipped, from its next draw. Ends by itself when Take isn't called any more.
    void Hide(bool hide);
} // namespace farplaneui::gamenames

#endif
