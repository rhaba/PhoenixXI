// Headless checks for src/lacsets.cpp (and the Lua text helpers in src/luasource.cpp): finding a
// LuAshitacast profile's sets table and one set in it, in the layouts /lac newlua, /lac addset and FarplaneUI's
// starter write, and editing it so the file still loads.
#include "lacsets.hpp"
#include "luasource.hpp"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace ls = farplaneui::lacsets;
namespace gs = farplaneui::luasrc;

static int failures = 0;

static void Check(bool ok, const char* expected)
{
    if (!ok)
    {
        std::fprintf(stderr, "FAIL: expected %s\n", expected);
        ++failures;
    }
}

static auto Compiles(const std::string& text) -> bool
{
    const std::string error = gs::CheckLuaSyntax(text, "profile.lua");
    if (!error.empty())
        std::fprintf(stderr, "  lua: %s\n", error.c_str());
    return error.empty();
}

static auto Names(const std::string& text) -> std::vector<std::string>
{
    std::vector<std::string> out;
    for (const auto& e : ls::ListEntries(text, ls::FindSetsTable(text)))
        out.push_back(e.name);
    return out;
}

static auto Block(const std::string& text, const std::string& name, ls::Entry* entry = nullptr) -> std::string
{
    ls::Entry e;
    if (!ls::FindSet(text, name, e))
        return "(none)";
    if (entry != nullptr)
        *entry = e;
    return text.substr(e.begin, e.end - e.begin);
}

// What /lac newlua writes (filetools.lua CreateProfile), cut short.
static const std::string kNewLua = "local profile = {};\nlocal sets = {\n};\nprofile.Sets = sets;\n\nprofile.Packer = {\n};\n\n"
                                   "profile.OnLoad = function()\n    gSettings.AllowAddSet = true;\nend\n\nreturn profile;\n";

// What /lac addset makes of it after two sets (filetools.lua WriteSet).
static const std::string kAddSet = "local profile = {};\nlocal sets = {\n    ['Idle'] = {\n        Main = 'Club',\n        Ear1 = 'Beetle Earring +1',\n"
                                   "        Ring1 = { Name = 'Chariot Band', Augment = 'HP+5' },\n    },\n    ['TP'] = {\n        Head = 'Emperor Hairpin',\n"
                                   "    },\n};\nprofile.Sets = sets;\nreturn profile;\n";

static void Tables(void)
{
    const auto t = ls::FindSetsTable(kNewLua);
    Check(t.open != ls::kNone && kNewLua[t.open] == '{' && kNewLua[t.close] == '}', "the /lac newlua sets table");
    Check(t.line == 2, "the sets table on line 2");
    Check(Names(kNewLua).empty(), "no sets in a new profile");

    // /lac addset prefers "local sets" over "profile.Sets", wherever each is.
    const std::string both = "local profile = {};\nprofile.Sets = { Other = {} };\nlocal sets = { Mine = {} };\nreturn profile;\n";
    Check(Names(both) == std::vector<std::string>{"Mine"}, "local sets over profile.Sets");
    // T{ }, other spacing, and look-alikes in comments and strings.
    const std::string t2 = "-- local sets = { Fake = {} }\nlocal s = 'local sets = {'\nlocal   Sets=T{ Real = {} }\nreturn 1\n";
    Check(Names(t2) == std::vector<std::string>{"Real"}, "local Sets = T{, not the comment or the string");
    const std::string pr = "local profile = {};\nprofile.Sets = T{\n    Idle = { Main = 'Club' },\n};\nreturn profile;\n";
    Check(Names(pr) == std::vector<std::string>{"Idle"}, "profile.Sets = T{");
    Check(ls::FindSetsTable("local x = 1\n").open == ls::kNone, "no sets table");
}

static void Entries(void)
{
    Check(Names(kAddSet) == std::vector<std::string>{"Idle", "TP"}, "the sets /lac addset wrote");
    ls::Entry e;
    Check(Block(kAddSet, "tp", &e).rfind("['TP'] = {", 0) == 0 && e.field && e.line == 8, "TP found by any case, on line 8");
    Check(Block(kAddSet, "Idle").find("Augment = 'HP+5' },\n    }") != std::string::npos, "Idle's block ends at its brace");

    // Groups give dotted names (/lac set Precast.Cure); a set whose only slot is an augmented table is a set.
    const std::string groups = "local sets = {\n    Precast = {\n        Cure = { Body = 'Heka\\'s Kalasiris' },\n        Fast = { Head = 'Warlock\\'s Chapeau' },\n"
                               "    },\n    Aug = { Main = { Name = 'Club', Augment = { [1] = 'DMG+1' } } },\n    Empty = {},\n    Combined = gFunc.Combine(sets_a, sets_b),\n"
                               "    'positional',\n};\nreturn sets;\n";
    Check(Names(groups) == std::vector<std::string>{"Precast.Cure", "Precast.Fast", "Aug", "Empty", "Combined"}, "groups, sets and other values");
    Check(Block(groups, "precast.fast") == "Fast = { Head = 'Warlock\\'s Chapeau' }", "a group's set by its dotted name");

    // Braces in strings and comments don't end a set.
    const std::string tricky = "local sets = {\n    Odd = { Main = 'A}b', -- }\n        Sub = \"{\" },\n    Next = {},\n};\nreturn sets;\n";
    Check(Names(tricky) == std::vector<std::string>{"Odd", "Next"}, "braces in strings and comments");

    // An assignment after the table runs later, so it is the one to edit.
    const std::string later = "local sets = {\n    Idle = { Main = 'Club' },\n};\nsets.Idle = gFunc.Combine(sets.TP, { Head = 'Cap' });\n"
                              "profile.Sets.TP = { Body = 'Mail' }\nreturn sets;\n";
    Check(Block(later, "Idle", &e).rfind("sets.Idle = gFunc.Combine", 0) == 0 && !e.field && e.line == 4, "the later sets.Idle assignment");
    Check(Block(later, "TP", &e) == "profile.Sets.TP = { Body = 'Mail' }" && !e.field, "a profile.Sets.TP assignment");
    std::string out;
    Check(!ls::SetSlot(Block(later, "Idle"), 4, "Cap", out), "a combined set refuses slot edits");
    Check(Block(later, "Missing") == "(none)", "a set that isn't written");
}

static void Writing(void)
{
    std::string slots[16];
    slots[0]  = "Club";
    slots[4]  = "Emperor Hairpin";
    slots[13] = "Assassin's Ring";
    Check(ls::FormatEntry("Idle", slots, "    ") ==
              "    Idle = {\n        Main = 'Club',\n        Head = 'Emperor Hairpin',\n        Ring1 = 'Assassin\\'s Ring',\n    },",
          "a new set in /lac addset's form, quotes escaped");

    std::string out;
    Check(ls::InsertEntry(kNewLua, "Idle", slots, out) && Compiles(out), "a set added to a new profile loads");
    Check(Names(out) == std::vector<std::string>{"Idle"}, "and is found again");
    std::string two;
    Check(ls::InsertEntry(out, "TP", slots, two) && Compiles(two) && Names(two) == std::vector<std::string>{"Idle", "TP"}, "a second set after it");
    const std::string oneLine = "local sets = { A = {} }\nreturn sets\n";
    Check(ls::InsertEntry(oneLine, "B", slots, out) && Compiles(out) && Names(out) == std::vector<std::string>{"A", "B"}, "a comma after a field without one");
    Check(!ls::InsertEntry("return 1\n", "B", slots, out), "no sets table, nothing added");
    Check(!ls::InsertEntry(kNewLua, "Group.B", slots, out), "a group's set isn't added");

    // CRLF files stay CRLF.
    std::string crlf = gs::BlockFromEditor(kNewLua, true);
    Check(ls::InsertEntry(crlf, "Idle", slots, out) && out.find("\n") == out.find("\r\n") + 1 && Compiles(out), "CRLF kept");
    bool lone = false;
    for (size_t i = 0; i < out.size(); ++i)
        lone = lone || (out[i] == '\n' && (i == 0 || out[i - 1] != '\r'));
    Check(!lone, "no bare LF in a CRLF file");

    // Removing: the middle set, the last set, a later assignment.
    ls::Entry e;
    Check(ls::FindSet(kAddSet, "Idle", e), "Idle to remove");
    out = ls::RemoveEntry(kAddSet, e);
    Check(Compiles(out) && Names(out) == std::vector<std::string>{"TP"}, "Idle removed, TP stays");
    Check(out.find("local sets = {\n    ['TP']") != std::string::npos, "its lines went with it");
    Check(ls::FindSet(out, "TP", e), "TP to remove");
    out = ls::RemoveEntry(out, e);
    Check(Compiles(out) && Names(out).empty(), "the last set removed");
    const std::string inline1 = "local sets = { A = {}, B = { Main = 'x' }, C = {} }\nreturn sets\n";
    Check(ls::FindSet(inline1, "B", e) && Compiles(ls::RemoveEntry(inline1, e)) &&
              Names(ls::RemoveEntry(inline1, e)) == std::vector<std::string>{"A", "C"}, "a set on a shared line");
    const std::string later = "local sets = { Idle = {} }\nsets.Idle = { Main = 'Club' } -- later\nreturn sets\n";
    Check(ls::FindSet(later, "Idle", e) && !e.field && ls::RemoveEntry(later, e).find("sets.Idle") == std::string::npos &&
              Compiles(ls::RemoveEntry(later, e)) && ls::FindSet(ls::RemoveEntry(later, e), "Idle", e) && e.field,
          "an assignment removed as a statement, the table's field found again");

    Check(ls::ValidName("Idle") && ls::ValidName("Precast_Fast") && ls::ValidName("Precast.Cure"), "valid names");
    Check(!ls::ValidName("") && !ls::ValidName("2H") && !ls::ValidName("a b") && !ls::ValidName("a..b") && !ls::ValidName("a.") &&
              !ls::ValidName(".a") && !ls::ValidName(std::string(49, 'a')),
          "invalid names");
}

static void Slots(void)
{
    const std::string idle = Block(kAddSet, "Idle");
    std::string out;
    Check(ls::SetSlot(idle, 0, "Warp Cudgel", out) && out.find("Main = 'Warp Cudgel',") != std::string::npos, "Main replaced");
    Check(ls::SetSlot(idle, 13, "Sniper's Ring", out) && out.find("Ring1 = 'Sniper\\'s Ring',") != std::string::npos &&
              out.find("Augment") == std::string::npos,
          "an augmented Ring1 replaced by a name");
    Check(ls::SetSlot(idle, 4, "Cap", out) && out.find("        Head = 'Cap',\n    }") != std::string::npos, "Head added in LuAshitacast's form");
    Check(ls::SetSlot(idle, 11, "", out) && out.find("Ear1") == std::string::npos && out.find("Main = 'Club',\n        Ring1") != std::string::npos,
          "clearing Ear1 removes its line");
    Check(ls::SetSlot("X = { main = 'a', Sub = 'b' }", 0, "", out) && out == "X = { Sub = 'b' }", "clearing an inline field, any case");
    Check(ls::SetSlot("X = { main = 'a' }", 0, "c", out) && out == "X = { main = 'c' }", "a lower-case slot name is replaced");
    // LuAshitacast doesn't read Windower's other names: left_ear isn't Ear1 there.
    Check(ls::SetSlot("X = { left_ear = 'a' }", 11, "b", out) && out.find("left_ear = 'a'") != std::string::npos && out.find("Ear1 = 'b'") != std::string::npos,
          "left_ear left alone");
    {
        std::string replaced = kAddSet;
        ls::Entry e;
        ls::FindSet(replaced, "Idle", e);
        ls::SetSlot(idle, 4, "Cap", out);
        replaced = gs::ReplaceRange(replaced, e.begin, e.end, out);
        Check(Compiles(replaced) && Names(replaced) == std::vector<std::string>{"Idle", "TP"}, "an edited set loads");
    }

    std::string worn[16];
    worn[0] = "Other Club";
    worn[1] = "Shield";
    worn[2] = "Bow";
    const std::string set = "X = {\n        Main = 'Club',\n        Sub = '',\n        Range = 'remove',\n    }";
    Check(ls::MergeWorn(set, worn, out) && out.find("Main = 'Club'") != std::string::npos && out.find("Sub = 'Shield'") != std::string::npos &&
              out.find("Range = 'remove'") != std::string::npos,
          "worn gear fills an empty slot, named ones and 'remove' stay");
    Check(!ls::MergeWorn("X = gFunc.Combine(a, b)", worn, out), "worn gear refuses a combined set");

    // The text helpers' own edge cases (they came over from GearSwap's set editor with these checks).
    Check(gs::CheckLuaSyntax("x = 'a':upper()", "w.lua").empty(), "method calls on string literals compile");
    Check(!gs::CheckLuaSyntax("x = {", "w.lua").empty(), "an unclosed table is caught before saving");
    Check(gs::IsValidUtf8("Walahra Turban \xE3\x83\xAF") && !gs::IsValidUtf8("Shift-JIS \x83\x8F") && !gs::IsValidUtf8("cut \xE3\x83"),
        "UTF-8 the text box keeps");
    Check(!gs::IsValidUtf8("emoji \xF0\x9F\x98\x80") && !gs::IsValidUtf8("overlong \xE0\x80\xAF") && !gs::IsValidUtf8("surrogate \xED\xA0\x80"),
        "4-byte, overlong and surrogate UTF-8 refused");
    {
        const std::string two = "a = 1\nb = {main='x'}\nc = 3\n";
        const size_t at       = two.find("b =");
        const auto span       = gs::StatementSpan(two, at, two.find('}') + 1);
        Check(two.substr(span.first, span.second - span.first) == "b = {main='x'}\n", "StatementSpan takes the whole line");
        Check(gs::ReplaceRange(two, at, two.find('}') + 1, "b = 2") == "a = 1\nb = 2\nc = 3\n", "ReplaceRange swaps just that text");
    }

    std::string shown;
    Check(gs::BlockForEditor("a\r\nb", true, shown) && shown == "a\nb" && gs::BlockFromEditor(shown, true) == "a\r\nb", "CRLF round trip");
    Check(!gs::BlockForEditor("a\rb", false, shown), "a lone CR can't be edited");
}

static void Starter(void)
{
    std::ifstream f(FARPLANEUI_SOURCE_DIR "/assets/luashitacast/starter.lua", std::ios::binary);
    const std::string starter((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    Check(!starter.empty(), "the starter asset");
    Check(ls::FindSetsTable(starter).open != ls::kNone && Names(starter).empty(), "the starter's empty sets table");
    std::string slots[16], out;
    slots[5] = "Scorpion Harness";
    Check(ls::InsertEntry(starter, "Idle", slots, out) && Compiles(out) && Names(out) == std::vector<std::string>{"Idle"}, "a set added to the starter loads");
}

int main(void)
{
    Tables();
    Entries();
    Writing();
    Slots();
    Starter();
    if (failures != 0)
    {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("lacsets: all checks passed\n");
    return 0;
}
