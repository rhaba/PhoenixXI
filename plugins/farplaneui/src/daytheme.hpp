/**
 * Farplane UI - the dock theme that changes with Vana'diel's time: Flower field by day and Moonlit lake by night.
 * Headless: tools/test_docktheme.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_DAYTHEME_HPP_INCLUDED
#define FARPLANEUI_DAYTHEME_HPP_INCLUDED
#pragma once

#include "docktheme.hpp"

namespace farplaneui::ember
{
    // Vana'diel hours. The game's night starts at 18:00 and the sun is up from 6:00.
    inline constexpr double kDawn = 6.0, kDusk = 18.0;

    // A theme for the day and the one that takes over at night.
    struct DayPair
    {
        DockTheme day, night;
    };
    inline constexpr DayPair kDayPairs[] = {{DockTheme::FlowerField, DockTheme::MoonlitLake}};
    // The pair the player's own pick belongs to; the first for a theme that is in none.
    constexpr auto PairOf(DockTheme picked) -> const DayPair&
    {
        for (const DayPair& p : kDayPairs)
            if (p.day == picked || p.night == picked)
                return p;
        return kDayPairs[0];
    }

    inline constexpr const char* kByHourName = "daynight"; // /fpui theme's argument for it

    constexpr auto ThemeAtHour(DockTheme picked, double hour) -> DockTheme { return hour >= kDawn && hour < kDusk ? PairOf(picked).day : PairOf(picked).night; }
} // namespace farplaneui::ember

#endif // FARPLANEUI_DAYTHEME_HPP_INCLUDED
