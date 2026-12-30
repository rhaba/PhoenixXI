/**
 * Farplane UI - which numbers in an action packet the damage meter counts. Headless: tools/test_damagecount.cpp.
 */
#ifndef FARPLANEUI_DAMAGECOUNT_HPP_INCLUDED
#define FARPLANEUI_DAMAGECOUNT_HPP_INCLUDED
#pragma once

#include "action.hpp"

namespace farplaneui::damagecount
{
    constexpr uint16_t kMsgCounter = 33; // "<attacker>'s attack is countered by <target>. <attacker> takes N points of damage."

    // Damage the target dealt back by countering this attack, which is in the packet's spikes part; 0 when it didn't.
    // A counter that hit a shadow has another message (its number is shadows). Spike spells are not counted.
    constexpr auto Countered(const action::Action& a) -> uint32_t
    {
        return a.hasSpikes && a.spikesMessage == kMsgCounter ? a.spikesParam : 0u;
    }
} // namespace farplaneui::damagecount

#endif
