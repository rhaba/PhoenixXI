/**
 * Farplane UI - a fishing cast that came back empty, read from the game's own line about it. The Fishing alert
 * (usability/ember_alerts.h) fires on one. Headless: tools/test_fishresult.cpp includes this without Ashita.
 *
 * Only the game's own lines count: each starts the line, so someone saying the words in chat does not fire it. Giving
 * up (reeling in on purpose) is not a miss.
 */
#ifndef FARPLANEUI_FISHRESULT_HPP_INCLUDED
#define FARPLANEUI_FISHRESULT_HPP_INCLUDED
#pragma once

#include <string>
#include <string_view>

namespace farplaneui::fishresult
{
    enum class Miss { None, Nothing, Lost, LineBroke, RodBroke };

    // The line without the game's colour and translate codes (0x1E / 0x1F and 0x7F, each with the byte after it) or
    // other control bytes, and without leading spaces.
    inline auto Plain(std::string_view line) -> std::string
    {
        std::string out;
        for (size_t i = 0; i < line.size(); ++i)
        {
            const auto c = static_cast<unsigned char>(line[i]);
            if (c == 0x1E || c == 0x1F || c == 0x7F)
                ++i;
            else if (c >= 0x20 && !(out.empty() && c == ' '))
                out += static_cast<char>(c);
        }
        return out;
    }

    inline auto Classify(std::string_view line) -> Miss
    {
        const std::string s = Plain(line);
        const auto starts = [&s](std::string_view p) { return std::string_view(s).substr(0, p.size()) == p; };
        if (starts("You didn't catch anything"))
            return Miss::Nothing;
        if (starts("You lost your catch"))
            return Miss::Lost;
        if (starts("Your line breaks"))
            return Miss::LineBroke;
        if (starts("Your rod breaks"))
            return Miss::RodBroke;
        return Miss::None;
    }

    // The banner's second line.
    constexpr auto Why(Miss m) -> const char*
    {
        switch (m)
        {
        case Miss::Nothing: return "Nothing on the line";
        case Miss::Lost: return "The fish got away";
        case Miss::LineBroke: return "Your line broke";
        case Miss::RodBroke: return "Your rod broke";
        default: return "";
        }
    }
} // namespace farplaneui::fishresult

#endif // FARPLANEUI_FISHRESULT_HPP_INCLUDED
