// Headless checks for src/lacedit.cpp, the set editor window's logic: slot values read as priority lists and
// written back so the profile still loads, undo / redo, the set groups, the broken-profile checks and their
// fixes, and the item picker's filters.
#include "lacedit.hpp"
#include "lacsets.hpp"
#include "luasource.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace le = farplaneui::lacedit;
namespace ls = farplaneui::lacsets;
namespace lu = farplaneui::luasrc;

static int failures = 0;

static void Check(bool ok, const char* expected)
{
    if (!ok)
    {
        std::fprintf(stderr, "FAIL: expected %s\n", expected);
        ++failures;
    }
}

static auto Loads(const std::string& text) -> bool { return lu::CheckLuaSyntax(text, "profile.lua").empty(); }

static const char* const kProfile = "local profile = {};\n"
                                    "local sets = {\n"
                                    "    Idle = {\n"
                                    "        Main = 'Earth Staff',\n"
                                    "        Body = 'Vermillion Cloak',\n"
                                    "    },\n"
                                    "    TP_Priority = {\n"
                                    "        Head = { { Name = 'Optical Hat', Level = 72 }, 'Emperor Hairpin' },\n"
                                    "        Ring = 'Sniper\\'s Ring',\n"
                                    "        Earring1 = 'Brutal Earring',\n"
                                    "    },\n"
                                    "    Idle = {\n"
                                    "        Feet = 'Herald\\'s Gaiters',\n"
                                    "        Hands = 'Not A Real Glove',\n"
                                    "    },\n"
                                    "};\n"
                                    "profile.Sets = sets;\n"
                                    "return profile;\n";

static void Slots(void)
{
    const le::SlotValue one = le::ParseSlot("'Sniper\\'s Ring'");
    Check(one.ok && !one.list && one.choices.size() == 1 && one.choices[0].name == "Sniper's Ring", "a quoted name, escape read");
    Check(le::FormatSlot(one) == "'Sniper\\'s Ring'", "a single name written back quoted");

    const le::SlotValue entry = le::ParseSlot("{ Name = 'Mandau', Level = 75, AugPath = 'A' }");
    Check(entry.ok && !entry.list && entry.choices[0].level == 75 && entry.choices[0].extra == "AugPath = 'A'", "an entry with a level and an extra field");
    Check(le::FormatSlot(entry) == "{ Name = 'Mandau', Level = 75, AugPath = 'A' }", "the entry written back with its extra field");

    le::SlotValue list = le::ParseSlot("{ { Name = 'Optical Hat', Level = 72 }, 'Emperor Hairpin', -- comment\n \"Bone Mask\" }");
    Check(list.ok && list.list && list.choices.size() == 3 && list.choices[1].name == "Emperor Hairpin" && list.choices[2].name == "Bone Mask",
          "a priority list of three, comments skipped");
    // Move the last up to the top, drop the middle: the editor's up / remove.
    std::swap(list.choices[0], list.choices[2]);
    list.choices.erase(list.choices.begin() + 1);
    Check(le::FormatSlot(list) == "{ 'Bone Mask', { Name = 'Optical Hat', Level = 72 } }", "the list written in its new order");

    Check(!le::ParseSlot("gear.Head").ok, "a variable is code, not editable");
    Check(!le::ParseSlot("gFunc.Combine(a, b)").ok, "a call is code");
    Check(!le::ParseSlot("{ Name = 'X', Level = 1.5 }").ok, "a non-integer level refused");
    Check(le::IsKeyword("Displaced") && le::IsKeyword("remove") && !le::IsKeyword("Removal Ring"), "LuAshitacast's slot words");

    // Writing a list into a set keeps the profile loading.
    const std::string block = "Idle = {\n        Main = 'Earth Staff',\n    }";
    std::string out;
    Check(lu::SetSlotValueInBlock(block, 4, le::FormatSlot(list), out, lu::kLacSlots), "a list written into a new slot");
    Check(out.find("Head = { 'Bone Mask', { Name = 'Optical Hat', Level = 72 } },") != std::string::npos, "the list's line");
    Check(Loads("local sets = {\n    " + out + ",\n};\n"), "the set with a list still loads");
}

static void Undo(void)
{
    le::History h;
    h.Reset("a");
    Check(!h.Dirty() && !h.CanUndo() && !h.CanRedo(), "a fresh history is clean");
    h.Edit("b");
    h.Edit("b"); // no change: no step
    h.Edit("c");
    Check(h.Text() == "c" && h.Dirty(), "two edits");
    Check(h.Undo() && h.Text() == "b" && h.Undo() && h.Text() == "a" && !h.Undo(), "undone back to the start");
    Check(!h.Dirty(), "back at the saved text: clean");
    Check(h.Redo() && h.Text() == "b", "redo");
    h.Edit("d");
    Check(!h.CanRedo() && h.Text() == "d", "an edit after undo drops redo");
    h.Saved();
    Check(!h.Dirty() && h.SavedText() == "d", "saved");
    Check(h.Undo() && h.Dirty(), "undo past a save is a change again");
    for (int n = 0; n < 300; ++n)
        h.Edit(std::to_string(n));
    int steps = 0;
    while (h.Undo())
        ++steps;
    Check(steps == 199, "history capped at 200 states");
}

static void Groups(void)
{
    Check(le::GroupOf("Idle") == le::Group::Idle && le::GroupOf("idle_refresh") == le::Group::Idle, "Idle sets");
    Check(le::GroupOf("TP_Acc") == le::Group::Tp && le::GroupOf("Tp.Hybrid") == le::Group::Tp, "TP sets");
    Check(le::GroupOf("WS_Savage") == le::Group::Ws && le::GroupOf("Weapon_Club") == le::Group::Weapon, "WS and weapon sets");
    Check(le::GroupOf("Precast") == le::Group::Other && le::GroupOf("TPBonus") == le::Group::Other, "the rest are Other");
    Check(le::UsesPriority("TP_Priority", "TP_Priority = { }"), "a _Priority name");
    Check(le::UsesPriority("Idle", "Idle = { Head = { 'A', 'B' } }") && !le::UsesPriority("Idle", "Idle = { Head = 'A' }"), "a list in a slot");
    Check(le::FreeName("Idle", {"idle", "Idle_2"}) == "Idle_3" && le::FreeName("New", {"Idle"}) == "New", "free names");
}

static void Edits(void)
{
    const std::string src = kProfile;
    ls::Entry e;
    Check(ls::FindSet(src, "TP_Priority", e), "TP_Priority found");
    std::string out;
    Check(le::RenameSet(src, e.begin, e.end, "TP_Acc_Priority", out) && out.find("    TP_Acc_Priority = {") != std::string::npos && Loads(out),
          "a set renamed");
    Check(!le::RenameSet(src, e.begin, e.end, "bad name", out), "a name with a space refused");
    const std::string assigned = "local sets = {};\nsets['Old'] = { Head = 'A' };\nreturn sets;\n";
    ls::Entry a;
    Check(ls::FindSet(assigned, "Old", a) && le::RenameSet(assigned, a.begin, a.end, "New", out) && out.find("sets['New'] =") != std::string::npos,
          "a sets['X'] assignment renamed inside its brackets");

    Check(ls::FindSet(src, "TP_Priority", e) && le::DuplicateSet(src, e.begin, e.end, "TP_Copy", out), "a set duplicated");
    ls::Entry copy;
    Check(ls::FindSet(out, "TP_Copy", copy) && Loads(out), "the copy found and the file loads");
    std::string head;
    Check(lu::SlotValueInBlock(out.substr(copy.begin, copy.end - copy.begin), 4, lu::kLacSlots, head) == 1 && le::ParseSlot(head).list,
          "the copy keeps the priority list");

    Check(le::ReadOnlyReason(src).empty(), "a sets table: editable");
    Check(!le::ReadOnlyReason("local profile = {}; profile.Sets = BuildSets(); return profile;").empty(), "sets built in code: read-only");
}

static void Problems(void)
{
    const std::string src = kProfile;
    const auto exists     = [](const std::string& n) { return n != "Not A Real Glove"; };
    auto found            = le::FindProblems(src, exists);
    int dup = 0, bad = 0, unknown = 0;
    for (const auto& p : found)
    {
        dup += p.kind == le::Problem::Kind::Duplicate ? 1 : 0;
        bad += p.kind == le::Problem::Kind::BadSlot ? 1 : 0;
        unknown += p.kind == le::Problem::Kind::UnknownItem ? 1 : 0;
    }
    Check(dup == 1 && bad == 2 && unknown == 1, "one duplicate, two bad slot names, one unknown item");

    // Fix them one at a time, as the window's Fix buttons do, until none is left.
    std::string text = src;
    for (int guard = 0; guard < 10; ++guard)
    {
        const auto now = le::FindProblems(text, exists);
        if (now.empty())
            break;
        std::string fixed;
        Check(le::Fix(text, now.front(), fixed), "each problem fixes");
        Check(Loads(fixed), "the profile loads after each fix");
        if (fixed == text)
            break;
        text = fixed;
    }
    Check(le::FindProblems(text, exists).empty(), "no problems left");
    Check(text.find("Ring1 = 'Sniper\\'s Ring'") != std::string::npos && text.find("Ear1 = 'Brutal Earring'") != std::string::npos,
          "Ring became Ring1, Earring1 became Ear1");
    Check(text.find("Idle_2 = {") != std::string::npos, "the second Idle renamed Idle_2");
    Check(text.find("Not A Real Glove") == std::string::npos && text.find("Hands") == std::string::npos, "the unknown glove taken out");

    const auto broken = le::FindProblems("local sets = {\n    Idle = { Head = 'A' \n};\n", exists);
    Check(broken.size() == 1 && broken[0].kind == le::Problem::Kind::Syntax, "a syntax error reported alone");
    std::string none;
    Check(!le::Fix("x", broken[0], none), "a syntax error has no automatic fix");
}

static void Picker(void)
{
    Check(le::IsUnusedItem(".") && le::IsUnusedItem(". .") && le::IsUnusedItem(""), "the game's unused item ids are not listed");
    Check(!le::IsUnusedItem("Bronze Cap") && !le::IsUnusedItem("Dst. Harness +1"), "a name with a dot in it is a real piece");
    std::vector<le::PickItem> items = {
        {1, "Optical Hat", "Accuracy+10 Evasion+10", 72, (1u << 1) | (1u << 6), 1u << 4, 1u << 0},
        {2, "Emperor Hairpin", "DEX+3 AGI+3 Evasion+10", 24, 0x7FFFFE, 1u << 4, 0},
        {3, "Brutal Earring", "Double Attack+5%", 75, 0x7FFFFE, (1u << 11) | (1u << 12), 1u << 8},
        {4, "Bone Mask", "", 9, 0x7FFFFE, 1u << 4, 0},
    };
    le::PickFilter f;
    Check(le::Filter(items, f).size() == 4, "no filter: all");
    f.slot = 4;
    auto r = le::Filter(items, f);
    Check(r.size() == 3 && items[r[0]].name == "Bone Mask", "head pieces by name");
    f.sort = le::Sort::LevelHigh;
    r      = le::Filter(items, f);
    Check(items[r[0]].name == "Optical Hat", "highest level first");
    f.minLevel = 10;
    f.maxLevel = 30;
    r          = le::Filter(items, f);
    Check(r.size() == 1 && items[r[0]].name == "Emperor Hairpin", "level 10-30");
    f = le::PickFilter{};
    f.text = "evasion";
    Check(le::Filter(items, f).size() == 2, "description text, case ignored");
    f = le::PickFilter{};
    f.owned = true;
    Check(le::Filter(items, f).size() == 2, "owned only");
    f.bag = 8;
    r     = le::Filter(items, f);
    Check(r.size() == 1 && items[r[0]].name == "Brutal Earring", "one bag (wardrobe)");
    f = le::PickFilter{};
    f.job = 6; // THF
    Check(le::Filter(items, f).size() == 4, "THF can wear all four");
    f.job = 3; // WHM
    Check(le::Filter(items, f).size() == 3, "WHM can't wear the Optical Hat");
}

int main(void)
{
    Slots();
    Undo();
    Groups();
    Edits();
    Problems();
    Picker();
    if (failures != 0)
    {
        std::fprintf(stderr, "lacedit: %d failed\n", failures);
        return 1;
    }
    std::printf("lacedit: all checks passed\n");
    return 0;
}
