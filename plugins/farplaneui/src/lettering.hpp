// FarplaneUI - the letters player and NPC names are drawn in (pure, tested headless by tools/test_lettering.cpp).
#pragma once

#include <string_view>

namespace farplaneui::lettering
{
    enum class Style : int
    {
        Farplane, // the monster nameplates' own
        Classic,  // slanted and widely spaced, like the game's
    };
    inline constexpr int kStyles = 2;
    inline constexpr const char* kNames[kStyles] = {"farplane", "classic"}; // for the command

    // A saved or typed number; anything else is the default.
    [[nodiscard]] constexpr auto FromInt(int v) -> Style { return v == static_cast<int>(Style::Classic) ? Style::Classic : Style::Farplane; }
    // By its lower-case name. False for any other word, with `out` left as it was.
    [[nodiscard]] constexpr auto FromName(std::string_view name, Style& out) -> bool
    {
        for (int i = 0; i < kStyles; ++i)
            if (name == kNames[i])
            {
                out = static_cast<Style>(i);
                return true;
            }
        return false;
    }
    // Monsters keep FarplaneUI's letters, whatever is chosen: their plates say more than a name.
    [[nodiscard]] constexpr auto For(Style chosen, bool monster) -> Style { return monster ? Style::Farplane : chosen; }
} // namespace farplaneui::lettering
