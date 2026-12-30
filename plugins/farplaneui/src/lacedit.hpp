/**
 * Farplane UI - the logic behind the LuAshitacast set editor window (/fpui sets), kept free of the game and of
 * ImGui so the tests run it headless: a slot's value read as a priority list and written back, the window's
 * undo / redo of the whole profile text, the left column's set groups, the checks for a broken profile (with
 * their fixes), and the item picker's filters.
 */
#ifndef FARPLANEUI_LACEDIT_HPP_INCLUDED
#define FARPLANEUI_LACEDIT_HPP_INCLUDED
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace farplaneui::lacedit
{
    // ---- A slot's value --------------------------------------------------------------------------------

    // One piece a slot can take. LuAshitacast's priority lists (gFunc.EvaluateLevels) take the first piece at or
    // under your level; `level` 0 = the file gives none.
    struct Choice
    {
        std::string name;
        int level{0};
        std::string extra; // other fields of a { Name = ... } entry (an augment, a bag), kept as written
    };
    struct SlotValue
    {
        bool ok{false};   // false: the value is code (a variable, a call), which the window shows but doesn't change
        bool list{false}; // a priority list: { 'A', { Name = 'B', Level = 60 } }
        std::vector<Choice> choices;
    };
    // `text` is the slot's value as Lua text (luasrc::SlotValueInBlock).
    auto ParseSlot(const std::string& text) -> SlotValue;
    // Lua text for the slot: a single piece with nothing else is written 'Name'; a list or a piece with a level
    // or extra fields as tables. "" when `v.choices` is empty (clear the slot instead).
    auto FormatSlot(const SlotValue& v) -> std::string;

    // remove / ignore / displaced: LuAshitacast's words for a slot, not items.
    auto IsKeyword(const std::string& name) -> bool;

    // ---- Undo ------------------------------------------------------------------------------------------

    // The profile's text, edit by edit. Everything stays here until Save writes Text(); Saved() marks that.
    class History
    {
    public:
        void Reset(std::string text);
        void Edit(std::string text); // a change: clears redo; an edit that changes nothing is dropped
        auto Undo(void) -> bool;
        auto Redo(void) -> bool;
        auto CanUndo(void) const -> bool { return at_ > 0; }
        auto CanRedo(void) const -> bool { return at_ + 1 < states_.size(); }
        auto Text(void) const -> const std::string& { return states_[at_]; }
        auto Dirty(void) const -> bool { return states_[at_] != saved_; }
        auto SavedText(void) const -> const std::string& { return saved_; }
        void Saved(void) { saved_ = states_[at_]; }

    private:
        static constexpr size_t kMax = 200; // whole-file copies: profiles are tens of KB
        std::vector<std::string> states_{std::string()};
        size_t at_{0};
        std::string saved_;
    };

    // ---- The set list ----------------------------------------------------------------------------------

    enum class Group : uint8_t
    {
        Idle,
        Tp,
        Ws,
        Weapon,
        Other,
    };
    inline constexpr const char* kGroupName[] = {"Idle", "TP", "Weapon skills", "Weapons", "Other"};
    // By the name's first word ("Idle_Refresh", "TP.Acc", "WS_Savage"), without regard to case.
    auto GroupOf(const std::string& setName) -> Group;
    // The set uses priority lists: its name ends in _Priority, or a slot is a list.
    auto UsesPriority(const std::string& setName, const std::string& block) -> bool;

    // A name for a copy or a new set: `base`, else base_2, base_3 ... whichever no set has (case ignored).
    auto FreeName(const std::string& base, const std::vector<std::string>& taken) -> std::string;
    // `source` with the set at [begin, end) called `name` (only the last part of a dotted or sets.X name changes).
    auto RenameSet(const std::string& source, size_t begin, size_t end, const std::string& name, std::string& out) -> bool;
    // `source` with a copy of the set at [begin, end) added as `name` at the end of the sets table.
    auto DuplicateSet(const std::string& source, size_t begin, size_t end, const std::string& name, std::string& out) -> bool;

    // Why the window can't edit this profile's sets ("" = it can): no sets table, its sets built in code.
    auto ReadOnlyReason(const std::string& source) -> std::string;

    // ---- Broken profiles -------------------------------------------------------------------------------

    struct Problem
    {
        enum class Kind : uint8_t
        {
            Syntax,      // the file doesn't load
            UnknownItem, // a name no item has
            BadSlot,     // a field LuAshitacast doesn't read as a slot ("Ring", "Earring1")
            Duplicate,   // a second set of the same name: LuAshitacast keeps one of them
        } kind{Kind::Syntax};
        std::string set;  // "" for Syntax
        int nth{0};       // which set of that name (0 = the first), for Duplicate and a problem inside a duplicate
        int slot{-1};     // UnknownItem: the slot, luasrc::kSetSlotName order
        std::string what; // the item, the field or the error
        std::string fix;  // what Fix does, in words ("" = nothing it can do)
    };
    using ItemExists = std::function<bool(const std::string&)>;
    auto FindProblems(const std::string& source, const ItemExists& exists) -> std::vector<Problem>;
    // `source` with `p` fixed: the unknown piece taken out, the field renamed to its slot (or removed when it
    // matches none), the second set renamed. False for a syntax error or a problem no longer there.
    auto Fix(const std::string& source, const Problem& p, std::string& out) -> bool;

    // ---- The item picker -------------------------------------------------------------------------------

    struct PickItem
    {
        uint16_t id{0};
        std::string name, desc;
        int level{0};
        uint32_t jobs{0};  // bit n = job n (WAR = 1), as the item data has it
        uint16_t slots{0}; // bit n = slot n, luasrc::kSetSlotName order
        uint32_t bags{0};  // bit n = you hold one in container n
    };
    // The game's item data fills unused equipment ids with ".", which no one can wear.
    auto IsUnusedItem(const std::string& name) -> bool;
    enum class Sort : uint8_t
    {
        Name,
        LevelHigh,
        LevelLow,
    };
    struct PickFilter
    {
        int bag{-1};       // -1 = every bag
        bool owned{false}; // only what you hold (in `bag`, or anywhere)
        int job{0};        // 0 = any job
        int minLevel{0}, maxLevel{99};
        int slot{-1};      // -1 = any slot
        std::string text;  // in the name or description, case ignored
        Sort sort{Sort::Name};
    };
    // Indices into `items` that pass, sorted.
    auto Filter(const std::vector<PickItem>& items, const PickFilter& f) -> std::vector<size_t>;
} // namespace farplaneui::lacedit

#endif
