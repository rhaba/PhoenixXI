/**
 * Farplane UI - Lua source text helpers for the LuAshitacast page: a set's slots in a profile's text, the in-game
 * text box's view of a block, and a syntax check before anything is written.
 *
 * No Ashita here, so the headless tests (tools/test_lacsets.cpp) cover it. Strings ('', "", [[ ]]) and comments
 * (--, --[[ ]]) are skipped everywhere, so braces and names inside them never count.
 */

#ifndef FARPLANEUI_LUASOURCE_HPP_INCLUDED
#define FARPLANEUI_LUASOURCE_HPP_INCLUDED

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <cstddef>
#include <string>
#include <utility>

namespace farplaneui::luasrc
{
    // `source` with [begin, end) replaced by `text`.
    auto ReplaceRange(const std::string& source, size_t begin, size_t end, const std::string& text) -> std::string;

    // "" if `source` compiles as Lua 5.1 (as LuAshitacast loads it), else the error message.
    auto CheckLuaSyntax(const std::string& source, const std::string& chunkName) -> std::string;

    // Whether the in-game text box can hold `s` unchanged: valid UTF-8 within U+0000..U+FFFF (no 4-byte
    // characters such as emoji, no overlong forms or surrogates). Other text would be rewritten by it.
    auto IsValidUtf8(const std::string& s) -> bool;

    // Equipment slots 0..15 in the order the equipment grid and the set editor use (Windower's order).
    inline constexpr const char* kSetSlotName[16] = {"main", "sub", "range", "ammo", "head", "body", "hands", "legs", "feet", "neck",
        "waist", "ear1", "ear2", "ring1", "ring2", "back"};

    // How a set's slots are written. LuAshitacast reads only its 16 names (any case) and treats a missing slot as
    // "leave it alone", so clearing a slot removes the field.
    struct SlotStyle
    {
        const char* const* names; // the 16 names new fields are written under (kSetSlotName order)
        char quote;               // around item names
        bool aliases;             // also match Windower's other names for a slot (left_ear, lring, ...)
        bool clearRemoves;        // clearing a slot removes its field; otherwise it is written as `empty`
        const char* indent;       // in front of a field added to the table
        const char* assign;       // between a field's name and its value
    };
    inline constexpr const char* kLacSlotName[16] = {"Main", "Sub", "Range", "Ammo", "Head", "Body", "Hands", "Legs", "Feet", "Neck",
        "Waist", "Ear1", "Ear2", "Ring1", "Ring2", "Back"};
    inline constexpr SlotStyle kLacSlots{kLacSlotName, '\'', false, true, "        ", " = "};

    // `block` is one set assignment. Writes `name` into equipment slot `slot` (0-15, kSetSlotName order), replacing
    // whatever value that slot had (a name, a { } entry, a variable). An empty `name` clears the slot (the style
    // says how). False when the value is not a single table: `out` is left unchanged.
    auto SetSlotInBlock(const std::string& block, int slot, const std::string& name, std::string& out, const SlotStyle& style) -> bool;

    // The same, with `value` already Lua text (a quoted name, or a priority list `{ 'A', { Name = 'B', Level = 60 } }`).
    auto SetSlotValueInBlock(const std::string& block, int slot, const std::string& value, std::string& out, const SlotStyle& style) -> bool;

    // The value written for `slot` in the set assignment `block` (the last field under any of the style's names
    // for it), as Lua text. -1: the value isn't a single table. 0: the slot isn't in it. 1: found, in `value`.
    auto SlotValueInBlock(const std::string& block, int slot, const SlotStyle& style, std::string& value) -> int;

    // `s` quoted as a Lua string with `quote` (' or "), for an item name.
    auto LuaQuoted(const std::string& s, char quote) -> std::string;

    // If s[i] starts a string or comment, the index just past it (a line comment stops before its newline);
    // otherwise i. The lexing every helper here shares, for other Lua text helpers (lacsets.hpp).
    auto SkipLuaNonCode(const std::string& s, size_t i) -> size_t;

    // A block of the file as the in-game text box shows it: CRLF becomes LF. False when the box couldn't give the
    // same bytes back (a lone CR, a NUL, a CRLF in an LF file, text that isn't UTF-8 the box keeps).
    auto BlockForEditor(const std::string& block, bool crlf, std::string& shown) -> bool;
    // The text box's text back as file text: LF becomes CRLF when the file uses CRLF.
    auto BlockFromEditor(const std::string& shown, bool crlf) -> std::string;

    // [begin, end) widened to the whole line when that statement is the only thing on it, including
    // one semicolon and the newline. Otherwise the semicolon after the expression is included and
    // the rest of the line stays.
    auto StatementSpan(const std::string& source, size_t begin, size_t end) -> std::pair<size_t, size_t>;
} // namespace farplaneui::luasrc

#endif
