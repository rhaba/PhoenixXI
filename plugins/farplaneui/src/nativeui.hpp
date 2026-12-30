// FarplaneUI - which of the game's own UI is hidden (pure, tested headless by tools/test_nativeui.cpp).
//
// The rule: FarplaneUI replaces the game's UI, so all of it is hidden, in every state (fishing, events, no target). A part
// stays only if it's listed here with the reason, or while the FarplaneUI panel in its place is off or can't work. A new
// game window or panel gets a line here; mod_native.cpp decides nothing by itself.
#pragma once

#include <string_view>

namespace farplaneui::nativeui
{
    struct Element
    {
        const char* key;       // its switch in the [native] settings
        const char* window;    // the game's name for it ("menu    <name>"), or what draws it
        const char* insteadOf; // what FarplaneUI shows for it; needed when it is hidden
        bool hidden;           // until the player says otherwise
        const char* whyShown;  // needed when it isn't hidden
    };

    inline constexpr Element kElements[] = {
        {"hideParty", "partywin", "the party panel, and the fishing bar for its fish gauge", true, nullptr},
        {"hideTargetFrame", "targetwi", "the target bar", true, nullptr},
        {"hideCompass", "compass", "the minimap and compass", true, nullptr},
        {"hideClock", "/clock", "the zone pill's clock", true, nullptr},
        {"hideBuffs", "buff", "the status icons", true, nullptr},
        {"hideCastBar", "casttime", "the cast bar", true, nullptr},
        {"hideGauge", "gaugewin", "the party panel", true, nullptr},
        {"hideExpandedLog", "fulllog", "the expanded chat log", true, nullptr},
        {"hideInput", "inline", "the chat window's input line", true, nullptr},
        {"hideNetstat", "netstat", "the network readout", true, nullptr},
        {"hideTitle", "titlewin", "the menu help panel", true, nullptr},
        {"hideHelp", "helpwind", "the menu help panel", true, nullptr},
    };

    [[nodiscard]] constexpr auto HideByDefault(std::string_view key) -> bool
    {
        for (const auto& e : kElements)
            if (key == e.key)
                return e.hidden;
        return true; // not listed: hidden, by the rule
    }

    // Raised when a part starts being hidden by default. Settings saved before that hold the old default, not a choice.
    // 2: hideTitle, hideHelp. 3: hideNetstat (off before then was the only way to see its numbers).
    inline constexpr int kHideSet = 3;

    // The game's party window: its list, and what it draws while a fish is on the line: the "Fish" bar by the rod and
    // the player's plate.
    struct Party
    {
        bool list{false}, gauge{false};
    };
    // `onTheLine`: a fish is. `fishBar`: FarplaneUI's fishing bar is on and works with this client.
    [[nodiscard]] constexpr auto PartyShown(bool hide, bool onTheLine, bool fishBar) -> Party { return {!hide, !hide || (onTheLine && !fishBar)}; }
    // The menu title and help strips, and the connection readout. `panel`: what shows the same (the menu help panel, the
    // network readout) is on and works.
    [[nodiscard]] constexpr auto StripShown(bool hide, bool panel) -> bool { return !hide || !panel; }
} // namespace farplaneui::nativeui
