/**
 * Farplane UI - what the quest panel says when it has no quest to list. Headless: tools/test_questtext.cpp.
 */
#ifndef FARPLANEUI_QUESTTEXT_HPP_INCLUDED
#define FARPLANEUI_QUESTTEXT_HPP_INCLUDED
#pragma once

namespace farplaneui::questtext
{
    // anyActive: accepted quests are known. logSeen: the server has sent a quest log since FarplaneUI loaded.
    constexpr auto Empty(bool anyData, bool anyActive, bool logSeen) -> const char*
    {
        if (!anyData)
            return "No quest data.";
        if (anyActive)
            return "Nothing tracked. Pick quests in /fpui > Quests.";
        return logSeen ? "No quests under way that this panel knows." : "No quests yet. Zone once so the server sends your quest log.";
    }
} // namespace farplaneui::questtext

#endif
