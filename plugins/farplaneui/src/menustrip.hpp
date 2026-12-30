// FarplaneUI - what the game's menu title and help strips say (pure, tested headless by tools/test_menustrip.cpp).
//
// Each strip is a window ("titlewin", "helpwind") whose owner holds three texts in a row, 203 bytes each and ending in a
// zero; the last one that isn't empty is what the strip shows. From our own reading of the client's memory on the map, the
// main menu, synthesis and bazaar menus. The game keeps them up to date while the strips are hidden.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace farplaneui::menustrip
{
    inline constexpr size_t kTextBytes = 203, kTexts = 3;
    inline constexpr uintptr_t kTitleTexts = 0x118, kHelpTexts = 0x94; // of the first text, from the owner

    // As the game stores it. `memory.U8(address, fallback)` reads a byte.
    template <typename Memory>
    [[nodiscard]] auto Shown(const Memory& memory, uintptr_t owner, uintptr_t texts) -> std::string
    {
        std::string out;
        if (owner == 0)
            return out;
        for (size_t i = kTexts; i-- > 0 && out.empty();)
        {
            const uintptr_t at = owner + texts + i * kTextBytes;
            for (size_t n = 0; n < kTextBytes; ++n)
            {
                const uint8_t c = memory.U8(at + n, 0);
                if (c == 0)
                    break;
                out += static_cast<char>(c);
            }
        }
        return out;
    }

    // Where the panel goes, w by h, when its own place is x, y: there, or right of the game's windows it would cover (some,
    // like the one that names a linkshell, open under it). Back to its own place if there's no room on the screen.
    // `boxes`: the windows, each with x0, y0, x1, y1.
    template <typename Boxes>
    [[nodiscard]] auto Beside(const Boxes& boxes, float x, float y, float w, float h, float gap, float screenW) -> float
    {
        float at = x;
        for (size_t tries = 0; tries <= boxes.size(); ++tries)
        {
            float past = at;
            for (const auto& b : boxes)
                if (b.x0 < at + w && b.x1 > at && b.y0 < y + h && b.y1 > y)
                    past = b.x1 + gap > past ? b.x1 + gap : past;
            if (past == at)
                return at;
            at = past;
            if (at + w > screenW)
                return x;
        }
        return x;
    }
} // namespace farplaneui::menustrip
