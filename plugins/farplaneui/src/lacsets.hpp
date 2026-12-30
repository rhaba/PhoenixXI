/**
 * Farplane UI - LuAshitacast profiles: where a gear set is written in a profile file, and editing it.
 *
 * Settings > LuAshitacast > Sets edits a profile's sets in game. A LuAshitacast profile writes its sets as fields
 * of one table, not as separate `sets.x = {...}` assignments:
 *     local sets = {
 *         Idle = { Main = 'Club', ... },
 *         ['Precast_Fast'] = { ... },
 *     };
 *     profile.Sets = sets;
 * That is the layout LuAshitacast's /lac newlua writes, FarplaneUI's starter uses and /lac addset rewrites
 * (filetools.lua SaveSet looks for "local sets = {", "local Sets = {" or "profile.Sets = {", with or without T).
 * This file does the text work without Ashita, so the headless test (tools/test_lacsets.cpp) covers it. The
 * lexing (strings, comments) and the slot edits inside one set are set_source's, in its LuAshitacast style.
 */

#ifndef FARPLANEUI_LACSETS_HPP_INCLUDED
#define FARPLANEUI_LACSETS_HPP_INCLUDED

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace farplaneui::lacsets
{
    inline constexpr size_t kNone = static_cast<size_t>(-1);

    // The profile's sets table: the braces of the first "local sets = {" form found, in /lac addset's order of
    // preference ("local sets", "local Sets", "profile.Sets"). Spaces may vary; text in strings and comments
    // doesn't count. open == kNone when there is none.
    struct Table
    {
        size_t open{kNone}, close{kNone};
        int line{0}; // 1-based line of the opening brace
    };
    auto FindSetsTable(const std::string& source) -> Table;

    // One set as the file writes it: [begin, end) is the whole field ("Idle = {...}") or assignment
    // ("sets.Idle = {...}"), the text the editor shows and set_source's slot edits take.
    struct Entry
    {
        std::string name;  // as written; a group's sets are "Group.Name"
        size_t begin{0}, end{0};
        int line{0};
        bool field{true};  // a field of the sets table (false: an assignment after it)
    };

    // The sets in the table, in file order. A field whose value is a table of tables with no slot among its
    // fields is a group: its sets are listed as "Group.Name" (LuAshitacast's /lac set takes the same dotted name).
    // Fields that aren't tables (a variable, gFunc.Combine(...)) are listed too; the slot edits refuse them.
    auto ListEntries(const std::string& source, const Table& table) -> std::vector<Entry>;

    // Where the set `name` is written. Names match without regard to case, as LuAshitacast looks them up. An
    // assignment after the table (`sets.Idle = ...` or `sets['Idle'] = ...`, where the table is `local sets`) wins
    // over the table's field, because it runs later. False when it isn't written in a form found here.
    auto FindSet(const std::string& source, const std::string& name, Entry& out) -> bool;

    // A name /lac set and the page can use: letters, digits and _, not starting with a digit, at most 48
    // characters. Dots separate a group's name from its set's.
    auto ValidName(const std::string& name) -> bool;

    // A new field for the sets table, as /lac addset writes one: `Name = {` then a line per filled slot
    // (`Main = 'Club',`, in the equipment screen's order) and `},`. `indent` goes in front of the name line.
    auto FormatEntry(const std::string& name, const std::string slots[16], const std::string& indent) -> std::string;

    // `source` with the set `name` added as the last field of the sets table. False (`out` unchanged) when the
    // file has no sets table, or `name` is a group's set ("Group.Name", which has to go in its group by hand).
    auto InsertEntry(const std::string& source, const std::string& name, const std::string slots[16], std::string& out) -> bool;

    // `source` without `entry`: a field goes with the comma after it and, when it is the only thing on its lines,
    // those whole lines; an assignment goes as a statement (set_source StatementSpan).
    auto RemoveEntry(const std::string& source, const Entry& entry) -> std::string;

    // `block` is one entry. Slots it doesn't name, or names as '' / "", get what is worn (`worn`, kSetSlotName
    // order; "" = nothing worn there, left alone). Slots it names stay, 'remove' and 'ignore' included. False when
    // the value isn't a single table (`out` unchanged).
    auto MergeWorn(const std::string& block, const std::string worn[16], std::string& out) -> bool;

    // `block` is one entry. Writes `name` into `slot` (kSetSlotName order) under LuAshitacast's slot name; an
    // empty `name` removes the slot from the set (LuAshitacast leaves a slot the set doesn't name alone).
    auto SetSlot(const std::string& block, int slot, const std::string& name, std::string& out) -> bool;
} // namespace farplaneui::lacsets

#endif
