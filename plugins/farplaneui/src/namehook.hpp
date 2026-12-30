/**
 * Farplane UI - whether the name gate (modules/gamenames.cpp) may take the game's name call, and where it passes the
 * names it doesn't hide. Headless: tools/test_namehook.cpp includes this without Ashita.
 *
 * Tsunagi points the same call at its own name code from the start, so the gate goes in front of it: a hidden name stops
 * at the gate, and every other goes on to Tsunagi, which draws it as it would have.
 */
#ifndef FARPLANEUI_NAMEHOOK_HPP_INCLUDED
#define FARPLANEUI_NAMEHOOK_HPP_INCLUDED
#pragma once

#include <cstdint>

namespace farplaneui::namehook
{
    enum class Do : uint8_t
    {
        Refuse, // write nothing
        Write,  // point the call at the gate
        Resume, // write nothing: a hook laid over the gate still leads to it
    };
    struct Plan
    {
        Do act{Do::Refuse};
        uintptr_t forward{0}; // where the gate passes a name it doesn't hide
    };

    // target: where the call goes now. isCode: that address is code in a loaded module. gate: ours.
    // leftWith: where the gate passes names since a Remove that found another hook over it; 0 when it came out cleanly.
    constexpr auto Decide(uintptr_t target, bool isCode, uintptr_t gate, uintptr_t leftWith) -> Plan
    {
        // The hook over ours calls the gate already. In front of it as well, the two would call each other for ever.
        if (leftWith != 0)
            return {Do::Resume, leftWith};
        if (target == 0 || target == gate || !isCode)
            return {};
        return {Do::Write, target};
    }
} // namespace farplaneui::namehook

#endif
