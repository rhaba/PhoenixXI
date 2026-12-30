/**
 * Farplane UI - the panels a player can switch on and off in one place: Settings > Look & Layout > Panels, and the eye on
 * a panel's label in /fpui edit. Each is a module's own Enabled switch ([<module>] show); this only lists them.
 * Headless: tools/test_panelswitch.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_PANELSWITCH_HPP_INCLUDED
#define FARPLANEUI_PANELSWITCH_HPP_INCLUDED
#pragma once

#include <iterator>
#include <string_view>

namespace farplaneui::panelswitch
{
    struct Switch
    {
        const char* module; // IModule::Name, whose ShownFlag this is
        const char* editId; // its panel in /fpui edit (usability/ember_usability.cpp), or "" when it has no label of its own there
        const char* label;  // as the Panels page lists it
        const char* about;  // the page's one line on it
    };
    // In the order the screen reads: the dock's panels left to right, then what sits above it, then the rest.
    inline constexpr Switch kSwitches[] = {
        {"chat", "chat", "Chat", "The chat log and its input line."},
        {"minimap", "minimap", "Minimap", "The map of the zone around you."},
        {"dps", "dock_dmg", "DPS meter", "Your party's damage, in the dock and on its side tab."},
        {"inventory", "", "Bag gauges", "How full your inventory and satchel are, under the DPS meter."},
        {"party", "party", "Party", "Your party's names, HP, MP and TP."},
        {"equip", "gear", "Gear grid", "Your equipment, slot by slot."},
        {"targetbar", "target", "Target bar", "What you have targeted, above the dock."},
        {"castbar", "castbar", "Cast bar", "Your spell or item as it casts."},
        {"points", "xp", "XP bar", "Experience, limit or capacity points, above the dock."},
        {"ticks", "resting", "Resting", "HP and MP ticks while you rest."},
        {"compass", "", "Compass and clock", "The compass, clock and zone name, on the chat panel."},
        {"menuhelp", "menuhelp", "Menu help", "An open game menu's title and what the chosen line does."},
        {"network", "network", "Network", "Bytes sent and received a second, and the connection's quality."},
        {"recast", "", "Timers", "Recasts, party abilities, party buffs and respawns."},
    };

    // The switch for a panel in /fpui edit; nullptr when that panel has none.
    constexpr auto ForEditPanel(std::string_view id) -> const Switch*
    {
        for (const Switch& s : kSwitches)
            if (!id.empty() && id == s.editId)
                return &s;
        return nullptr;
    }
} // namespace farplaneui::panelswitch

#endif // FARPLANEUI_PANELSWITCH_HPP_INCLUDED
