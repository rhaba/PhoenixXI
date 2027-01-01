/**
 * Farplane UI - what's new in each version, for the tour that runs once after an update (usability/ember_usability.cpp).
 * Headless: tools/test_whatsnew.cpp includes this without Ashita.
 *
 * Each release adds its highlights to kNotes. A character remembers the last version whose notes it saw (tour_seen,
 * per character); on login, the notes of every newer version up to this one run as a short tour.
 */
#ifndef FARPLANEUI_WHATSNEW_HPP_INCLUDED
#define FARPLANEUI_WHATSNEW_HPP_INCLUDED
#pragma once

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

namespace farplaneui::whatsnew
{
    struct Note
    {
        int version;       // in hundredths: 335 is 3.35
        const char* title; // caps, as tour titles are
        const char* body;
        const char* page;  // Settings page its "Show me" opens: a module name, "@theme", or null for none
    };

    inline constexpr Note kNotes[] = {
        {335, "NEW THEME: PHOENIX WINTER",
         "Night-blue panels, ice-blue edges and icicles along the top. The dock has five looks now: Brass, Crystal, "
         "Metalworks, Whitegate and Phoenix Winter. Pick one in Settings > Theme & Layout, or type /fpui theme winter.",
         "@theme"},
        {335, "NEW LAYOUT: PANELS",
         "The dock's layout is now chosen apart from its look. Panels takes the dock away and leaves each panel free: "
         "start from the Dock, Corners or Party left arrangement, then move anything with /fpui edit.",
         "@theme"},
        {335, "SHOW ONLY WHAT YOU WANT",
         "Turn any panel off, like the gear grid or the compass, in Settings > Look & Layout > Panels. In /fpui edit, "
         "the eye on each panel's label does the same. The others stay where they are.",
         "panels"},
        {336, "LUASHITACAST, FROM SETTINGS",
         "A LuAshitacast page shows whether it's loaded and which profile it has, loads and reloads your profiles, and "
         "locks gear slots. LuAshitacast stays its own addon: the page sends its /lac commands.",
         "luashitacast"},
        {336, "A PROFILE FOR EVERY JOB",
         "No profile for this job? The page creates one from FarplaneUI's starter, then fills it with \"Save what I'm "
         "wearing\". Replacing one you have backs up your profile folder first and asks twice.",
         "luashitacast"},
        {337, "ONE SET EDITOR",
         "/fpui sets shows your LuAshitacast sets as the equipment grid, with an item picker to click or drag from. It "
         "finds broken sets and fixes them, and nothing is written until you Save, which backs up your folder first.",
         "luashitacast"},
        {337, "RAG'S PROFILES",
         "New profile now offers Rag's profile for your job (18 jobs, made for the 75 era) with the common files it "
         "loads. Before it loads then lists what to set by hand, each with a button that opens the file.",
         "luashitacast"},
        {337, "GEARSWAP IS GONE",
         "FarplaneUI no longer runs Windower's GearSwap. Use LuAshitacast, which Settings > LuAshitacast manages. Your "
         "GearSwap files stay in config\\farplaneui\\gearswap for reference.",
         "luashitacast"},
        {338, "DELETE A SET",
         "The set editor's buttons above the list of sets now wrap onto a second line, so Delete is no longer cut off. "
         "Click it twice to delete a set; Undo brings it back.",
         "luashitacast"},
        {339, "EVERYONE'S NAME, RESTYLED",
         "Players', NPCs' and pets' names now match the monster nameplates, with badges for linkshell, away, bazaar and "
         "more. For slanted letters like the game's own, choose Classic lettering.",
         "nameplates"},
        {339, "SKILL-UP FINDER",
         "Pick a weapon or magic skill to see which zones and monsters can still raise it, and where they are on the map. "
         "Open it here or type /fpui skillup.",
         "skillup"},
        {339, "MENU HELP AND NETWORK",
         "Two small panels replace the last of the game's own: what the open menu's line does, at the top left, and bytes "
         "sent and received with the connection's quality, at the top right. Each has a switch here.",
         "panels"},
        {340, "NEW THEMES: FLOWER FIELD, MOONLIT LAKE",
         "Two looks with Farplane's own landscape rising out of the dock: dusk in gold and orange, or after dark in teal. "
         "Pick one here, or type /fpui theme flowerfield or moonlitlake.",
         "@theme"},
        {340, "A THEME FOR DAY AND NIGHT",
         "Turn on \"Change with Vana'diel time\" for Flower field from 6:00 and Moonlit lake from 18:00. It's under Dock "
         "theme here, or type /fpui theme daynight. Picking any theme turns it off.",
         "@theme"},
    };

    // 3.35 -> 335. Rounded: 3.35 is not exact as a double.
    constexpr auto Code(double version) -> int { return static_cast<int>(version * 100.0 + 0.5); }

    // A saved tour_seen; anything unreadable counts as never seen.
    inline auto ParseSeen(const std::string& s) -> int
    {
        char* end = nullptr;
        const long v = std::strtol(s.c_str(), &end, 10);
        return (s.empty() || end == nullptr || *end != '\0' || v < 0 || v > 100000) ? 0 : static_cast<int>(v);
    }

    // The notes newer than `seen`, up to `current`, oldest first.
    inline auto Since(int seen, int current) -> std::vector<const Note*>
    {
        std::vector<const Note*> out;
        for (const Note& n : kNotes)
            if (n.version > seen && n.version <= current)
                out.push_back(&n);
        return out;
    }

    // "3.35" for a title.
    inline auto Label(int code) -> std::string
    {
        const int minor = code % 100;
        return std::to_string(code / 100) + (minor < 10 ? ".0" : ".") + std::to_string(minor);
    }
} // namespace farplaneui::whatsnew

#endif // FARPLANEUI_WHATSNEW_HPP_INCLUDED
