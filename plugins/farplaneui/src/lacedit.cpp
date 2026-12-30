/**
 * Farplane UI - the set editor window's logic: lacedit.hpp.
 */
#include "lacedit.hpp"

#include "lacsets.hpp"
#include "luasource.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace farplaneui::lacedit
{
    namespace
    {
        auto Lower(std::string s) -> std::string
        {
            for (char& c : s)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return s;
        }
        auto IsIdentChar(char c) -> bool { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

        // A reader over one Lua value: enough of Lua's syntax for what a set's slot holds (strings, numbers,
        // names, tables). Anything else (a call, an operator) stops it, and the value counts as code.
        struct Reader
        {
            const std::string& s;
            size_t i{0};

            void Space(void)
            {
                for (;;)
                {
                    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i])) != 0)
                        ++i;
                    if (s.compare(i, 2, "--") != 0)
                        return;
                    i = luasrc::SkipLuaNonCode(s, i);
                }
            }
            auto Peek(void) -> char
            {
                Space();
                return i < s.size() ? s[i] : '\0';
            }
            auto Eat(char c) -> bool
            {
                if (Peek() != c)
                    return false;
                ++i;
                return true;
            }
            auto String(std::string& out) -> bool
            {
                out.clear();
                const char q = Peek();
                if (q == '[')
                {
                    // [[long]] or [=[long]=]: no escapes inside.
                    size_t j = i + 1, eqs = 0;
                    while (j < s.size() && s[j] == '=')
                        ++j, ++eqs;
                    if (j >= s.size() || s[j] != '[')
                        return false;
                    const std::string close = "]" + std::string(eqs, '=') + "]";
                    const size_t end        = s.find(close, j + 1);
                    if (end == std::string::npos)
                        return false;
                    out = s.substr(j + 1, end - j - 1);
                    i   = end + close.size();
                    return true;
                }
                if (q != '\'' && q != '"')
                    return false;
                for (size_t j = i + 1; j < s.size(); ++j)
                {
                    const char c = s[j];
                    if (c == q)
                    {
                        i = j + 1;
                        return true;
                    }
                    if (c == '\n')
                        return false;
                    if (c == '\\' && j + 1 < s.size())
                    {
                        const char e = s[++j];
                        out.push_back(e == 'n' ? '\n' : e == 't' ? '\t' : e);
                    }
                    else
                        out.push_back(c);
                }
                return false;
            }
            auto Ident(std::string& out) -> bool
            {
                out.clear();
                const char c = Peek();
                if (std::isalpha(static_cast<unsigned char>(c)) == 0 && c != '_')
                    return false;
                while (i < s.size() && IsIdentChar(s[i]))
                    out.push_back(s[i++]);
                return true;
            }
            auto Number(int& out) -> bool
            {
                const char c = Peek();
                if (std::isdigit(static_cast<unsigned char>(c)) == 0)
                    return false;
                long v = 0;
                while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i])) != 0)
                    v = std::min(v * 10 + (s[i++] - '0'), 100000L);
                if (i < s.size() && (IsIdentChar(s[i]) || s[i] == '.'))
                    return false; // 1.5, 0x10: not a level
                out = static_cast<int>(v);
                return true;
            }
            // Any value this reader knows: a string, a number, true / false / nil, a table of those.
            auto Value(void) -> bool
            {
                const char c = Peek();
                std::string word;
                int n = 0;
                if (c == '\'' || c == '"' || (c == '[' && i + 1 < s.size() && (s[i + 1] == '[' || s[i + 1] == '=')))
                    return String(word);
                if (std::isdigit(static_cast<unsigned char>(c)) != 0)
                    return Number(n);
                if (c == '{')
                {
                    ++i;
                    while (!Eat('}'))
                    {
                        if (!Field())
                            return false;
                        if (!Eat(',') && !Eat(';') && Peek() != '}')
                            return false;
                    }
                    return true;
                }
                return Ident(word) && (word == "true" || word == "false" || word == "nil");
            }
            // `name = value`, `['name'] = value` or a value.
            auto Field(void) -> bool
            {
                const size_t at = i;
                std::string key;
                if (Ident(key) && Eat('='))
                    return Value();
                i = at;
                if (Peek() == '[' && i + 1 < s.size() && s[i + 1] != '[' && s[i + 1] != '=')
                {
                    ++i;
                    return String(key) && Eat(']') && Eat('=') && Value();
                }
                i = at;
                return Value();
            }
        };

        // { Name = 'x', Level = 75, ... } after its '{'.
        auto Entry(Reader& r, Choice& out) -> bool
        {
            out = Choice{};
            bool named = false;
            while (!r.Eat('}'))
            {
                r.Space();
                const size_t start = r.i;
                std::string key;
                if (!r.Ident(key) || !r.Eat('='))
                    return false;
                if (key == "Name")
                {
                    if (!r.String(out.name))
                        return false;
                    named = true;
                }
                else if (key == "Level")
                {
                    if (!r.Number(out.level))
                        return false;
                }
                else
                {
                    if (!r.Value())
                        return false;
                    out.extra += (out.extra.empty() ? "" : ", ") + r.s.substr(start, r.i - start);
                }
                if (!r.Eat(',') && !r.Eat(';') && r.Peek() != '}')
                    return false;
            }
            return named;
        }

        auto FormatChoice(const Choice& c, bool bare) -> std::string
        {
            const std::string q = luasrc::LuaQuoted(c.name, '\'');
            if (bare && c.level <= 0 && c.extra.empty())
                return q;
            std::string o = "{ Name = " + q;
            if (c.level > 0)
                o += ", Level = " + std::to_string(c.level);
            if (!c.extra.empty())
                o += ", " + c.extra;
            return o + " }";
        }

        // A set's slot index for a field name, any case; -1 when LuAshitacast reads it as no slot.
        auto SlotIndex(const std::string& key) -> int
        {
            for (int n = 0; n < 16; ++n)
                if (_stricmp(key.c_str(), luasrc::kLacSlotName[n]) == 0)
                    return n;
            return -1;
        }
        // What a misnamed field most likely meant (Windower's names, a missing number, a plural dropped).
        auto MeantSlot(const std::string& key) -> int
        {
            static constexpr struct
            {
                const char* name;
                int slot;
            } kMeant[] = {
                {"ranged", 2},    {"hand", 6},      {"leg", 7},        {"foot", 8},       {"feets", 8},       {"belt", 10},
                {"ear", 11},      {"earring", 11},  {"earring1", 11},  {"left_ear", 11},  {"lear", 11},       {"earring2", 12},
                {"right_ear", 12}, {"rear", 12},    {"ring", 13},      {"left_ring", 13}, {"lring", 13},      {"right_ring", 14},
                {"rring", 14},    {"cape", 15},     {"mantle", 15},    {"cloak", 5},      {"neck1", 9},       {"waist1", 10},
            };
            const std::string k = Lower(key);
            for (const auto& m : kMeant)
                if (k == m.name)
                    return m.slot;
            return -1;
        }

        struct Field
        {
            std::string key;
            size_t keyBegin{0}, keyEnd{0}, begin{0}, end{0}; // [begin, end): the field and the comma after it
        };
        // The `name = value` fields at the top of the table that is `block`'s value.
        auto Fields(const std::string& block) -> std::vector<Field>
        {
            std::vector<Field> out;
            size_t eq = 0;
            for (size_t j = 0; j < block.size();)
            {
                const size_t skip = luasrc::SkipLuaNonCode(block, j);
                if (skip != j)
                {
                    j = skip;
                    continue;
                }
                if (block[j] == '=')
                {
                    eq = j;
                    break;
                }
                ++j;
            }
            Reader r{block, eq + 1};
            if (eq == 0 || !r.Eat('{'))
                return out;
            while (!r.Eat('}'))
            {
                r.Space();
                Field f;
                f.begin = r.i;
                std::string key;
                const size_t at = r.i;
                if (r.Ident(key) && r.Eat('='))
                {
                    f.key      = key;
                    f.keyBegin = at;
                    f.keyEnd   = at + key.size();
                }
                else
                    r.i = at;
                if (!f.key.empty() ? !r.Value() : !r.Field())
                    return {};
                if (!r.Eat(',') && !r.Eat(';') && r.Peek() != '}')
                    return {};
                f.end = r.i;
                if (!f.key.empty())
                    out.push_back(std::move(f));
            }
            return out;
        }

        auto Entries(const std::string& source) -> std::vector<lacsets::Entry>
        {
            const auto table = lacsets::FindSetsTable(source);
            std::vector<lacsets::Entry> all = lacsets::ListEntries(source, table);
            return all;
        }
        // The nth set called `name` (case ignored).
        auto Nth(const std::vector<lacsets::Entry>& entries, const std::string& name, int nth) -> const lacsets::Entry*
        {
            int seen = 0;
            for (const auto& e : entries)
                if (_stricmp(e.name.c_str(), name.c_str()) == 0 && seen++ == nth)
                    return &e;
            return nullptr;
        }
        auto Names(const std::vector<lacsets::Entry>& entries) -> std::vector<std::string>
        {
            std::vector<std::string> out;
            for (const auto& e : entries)
                out.push_back(e.name);
            return out;
        }
    } // namespace

    auto ParseSlot(const std::string& text) -> SlotValue
    {
        SlotValue v;
        Reader r{text};
        const char c = r.Peek();
        Choice one;
        if (c == '\'' || c == '"')
        {
            if (!r.String(one.name))
                return v;
            v.choices.push_back(std::move(one));
        }
        else if (r.Eat('{'))
        {
            // { Name = ... } is one piece; { 'A', { Name = 'B' } } is a list.
            const size_t at = r.i;
            std::string key;
            if (r.Ident(key) && r.Eat('='))
            {
                r.i = at;
                if (!Entry(r, one))
                    return v;
                v.choices.push_back(std::move(one));
            }
            else
            {
                r.i    = at;
                v.list = true;
                while (!r.Eat('}'))
                {
                    if (r.Peek() == '{')
                    {
                        ++r.i;
                        if (!Entry(r, one))
                            return v;
                    }
                    else
                    {
                        one = Choice{};
                        if (!r.String(one.name))
                            return v;
                    }
                    v.choices.push_back(std::move(one));
                    if (!r.Eat(',') && !r.Eat(';') && r.Peek() != '}')
                        return v;
                }
            }
        }
        else
            return v;
        v.ok = r.Peek() == '\0';
        return v;
    }

    auto FormatSlot(const SlotValue& v) -> std::string
    {
        if (v.choices.empty())
            return {};
        if (!v.list && v.choices.size() == 1)
            return FormatChoice(v.choices[0], true);
        std::string o = "{ ";
        for (size_t n = 0; n < v.choices.size(); ++n)
            o += (n == 0 ? "" : ", ") + FormatChoice(v.choices[n], true);
        return o + " }";
    }

    auto IsKeyword(const std::string& name) -> bool
    {
        const std::string n = Lower(name);
        return n == "remove" || n == "ignore" || n == "displaced";
    }

    // ---- History ---------------------------------------------------------------------------------------

    void History::Reset(std::string text)
    {
        saved_ = text;
        states_.assign(1, std::move(text));
        at_ = 0;
    }

    void History::Edit(std::string text)
    {
        if (text == states_[at_])
            return;
        states_.resize(at_ + 1);
        states_.push_back(std::move(text));
        if (states_.size() > kMax)
            states_.erase(states_.begin());
        at_ = states_.size() - 1;
    }

    auto History::Undo(void) -> bool
    {
        if (at_ == 0)
            return false;
        --at_;
        return true;
    }

    auto History::Redo(void) -> bool
    {
        if (at_ + 1 >= states_.size())
            return false;
        ++at_;
        return true;
    }

    // ---- The set list ----------------------------------------------------------------------------------

    auto GroupOf(const std::string& setName) -> Group
    {
        const std::string n = Lower(setName);
        const std::string first = n.substr(0, n.find_first_of("_."));
        if (first == "idle")
            return Group::Idle;
        if (first == "tp")
            return Group::Tp;
        if (first == "ws")
            return Group::Ws;
        if (first == "weapon" || first == "weapons")
            return Group::Weapon;
        return Group::Other;
    }

    auto UsesPriority(const std::string& setName, const std::string& block) -> bool
    {
        constexpr const char* kSuffix = "_priority";
        const std::string n = Lower(setName);
        if (n.size() > std::strlen(kSuffix) && n.compare(n.size() - std::strlen(kSuffix), std::string::npos, kSuffix) == 0)
            return true;
        for (int s = 0; s < 16; ++s)
        {
            std::string value;
            if (luasrc::SlotValueInBlock(block, s, luasrc::kLacSlots, value) == 1 && ParseSlot(value).list)
                return true;
        }
        return false;
    }

    auto FreeName(const std::string& base, const std::vector<std::string>& taken) -> std::string
    {
        auto used = [&](const std::string& n) {
            return std::any_of(taken.begin(), taken.end(), [&](const std::string& t) { return _stricmp(t.c_str(), n.c_str()) == 0; });
        };
        if (!used(base))
            return base;
        for (int k = 2;; ++k)
            if (const std::string n = base + "_" + std::to_string(k); !used(n))
                return n;
    }

    auto RenameSet(const std::string& source, size_t begin, size_t end, const std::string& name, std::string& out) -> bool
    {
        const bool ident = !name.empty() && name.size() <= 48 && (std::isalpha(static_cast<unsigned char>(name[0])) != 0 || name[0] == '_') &&
                           std::all_of(name.begin(), name.end(), IsIdentChar);
        if (!ident || end > source.size() || begin >= end)
            return false;
        size_t eq = std::string::npos;
        for (size_t j = begin; j < end;)
        {
            const size_t skip = luasrc::SkipLuaNonCode(source, j);
            if (skip != j)
            {
                j = skip;
                continue;
            }
            if (source[j] == '=')
            {
                eq = j;
                break;
            }
            ++j;
        }
        if (eq == std::string::npos)
            return false;
        size_t last = eq;
        while (last > begin && std::isspace(static_cast<unsigned char>(source[last - 1])) != 0)
            --last;
        if (last > begin && source[last - 1] == ']')
        {
            // sets['Idle'] = ...: the quoted name inside the brackets.
            const size_t open = source.rfind('[', last - 1);
            if (open == std::string::npos || open < begin)
                return false;
            out = luasrc::ReplaceRange(source, open, last, "[" + luasrc::LuaQuoted(name, '\'') + "]");
            return true;
        }
        size_t first = last;
        while (first > begin && IsIdentChar(source[first - 1]))
            --first;
        if (first == last)
            return false;
        out = luasrc::ReplaceRange(source, first, last, name);
        return true;
    }

    auto DuplicateSet(const std::string& source, size_t begin, size_t end, const std::string& name, std::string& out) -> bool
    {
        if (end > source.size() || begin >= end)
            return false;
        const std::string block = source.substr(begin, end - begin);
        const size_t eq         = block.find('=');
        const size_t brace      = eq == std::string::npos ? eq : block.find('{', eq);
        if (brace == std::string::npos)
            return false;
        const std::string empty[16];
        std::string added;
        lacsets::Entry e;
        if (!lacsets::InsertEntry(source, name, empty, added) || !lacsets::FindSet(added, name, e))
            return false;
        const size_t newBrace = added.find('{', added.find('=', e.begin));
        if (newBrace == std::string::npos || newBrace >= e.end)
            return false;
        out = luasrc::ReplaceRange(added, newBrace, e.end, block.substr(brace));
        return true;
    }

    auto ReadOnlyReason(const std::string& source) -> std::string
    {
        if (lacsets::FindSetsTable(source).open == lacsets::kNone)
            return "This profile has no `local sets = { ... }` table: its sets are built in code or loaded from another file, so "
                   "they are shown here but not changed. Edit them in the file.";
        return {};
    }

    // ---- Broken profiles -------------------------------------------------------------------------------

    auto FindProblems(const std::string& source, const ItemExists& exists) -> std::vector<Problem>
    {
        std::vector<Problem> out;
        if (const std::string error = luasrc::CheckLuaSyntax(source, "profile"); !error.empty())
        {
            out.push_back(Problem{Problem::Kind::Syntax, {}, 0, -1, error, {}});
            return out; // nothing past this can be trusted
        }
        const auto entries = Entries(source);
        for (size_t n = 0; n < entries.size(); ++n)
        {
            const auto& e = entries[n];
            int nth       = 0;
            for (size_t m = 0; m < n; ++m)
                nth += _stricmp(entries[m].name.c_str(), e.name.c_str()) == 0 ? 1 : 0;
            if (nth > 0)
                out.push_back(Problem{Problem::Kind::Duplicate, e.name, nth, -1, e.name,
                                      "Rename it " + FreeName(e.name, Names(entries))});
            const std::string block = source.substr(e.begin, e.end - e.begin);
            for (const auto& f : Fields(block))
            {
                if (SlotIndex(f.key) >= 0)
                    continue;
                const int meant = MeantSlot(f.key);
                out.push_back(Problem{Problem::Kind::BadSlot, e.name, nth, -1, f.key,
                                      meant >= 0 ? std::string("Call it ") + luasrc::kLacSlotName[meant] : std::string("Remove it")});
            }
            if (!exists)
                continue;
            for (int s = 0; s < 16; ++s)
            {
                std::string value;
                if (luasrc::SlotValueInBlock(block, s, luasrc::kLacSlots, value) != 1)
                    continue;
                const SlotValue v = ParseSlot(value);
                for (const auto& c : v.ok ? v.choices : std::vector<Choice>{})
                    if (!c.name.empty() && !IsKeyword(c.name) && !exists(c.name))
                        out.push_back(Problem{Problem::Kind::UnknownItem, e.name, nth, s, c.name,
                                              std::string("Take it out of ") + luasrc::kLacSlotName[s]});
            }
        }
        return out;
    }

    auto Fix(const std::string& source, const Problem& p, std::string& out) -> bool
    {
        if (p.kind == Problem::Kind::Syntax)
            return false;
        const auto entries     = Entries(source);
        const lacsets::Entry* e = Nth(entries, p.set, p.nth);
        if (e == nullptr)
            return false;
        const std::string block = source.substr(e->begin, e->end - e->begin);
        switch (p.kind)
        {
        case Problem::Kind::Duplicate:
            return RenameSet(source, e->begin, e->end, FreeName(p.set, Names(entries)), out);
        case Problem::Kind::BadSlot:
        {
            const auto fields = Fields(block);
            const auto f = std::find_if(fields.begin(), fields.end(), [&](const Field& x) { return x.key == p.what; });
            if (f == fields.end())
                return false;
            const int meant   = MeantSlot(f->key);
            const bool taken  = meant >= 0 && std::any_of(fields.begin(), fields.end(), [&](const Field& x) { return SlotIndex(x.key) == meant; });
            std::string fixed = block;
            if (meant >= 0 && !taken)
                fixed.replace(f->keyBegin, f->keyEnd - f->keyBegin, luasrc::kLacSlotName[meant]);
            else
            {
                // The whole line when the field is alone on it.
                size_t b = f->begin, en = f->end;
                while (b > 0 && (fixed[b - 1] == ' ' || fixed[b - 1] == '\t'))
                    --b;
                size_t after = en;
                while (after < fixed.size() && (fixed[after] == ' ' || fixed[after] == '\t'))
                    ++after;
                if ((b == 0 || fixed[b - 1] == '\n') && after < fixed.size() && (fixed[after] == '\n' || fixed[after] == '\r'))
                    en = fixed.find('\n', after) + 1;
                fixed.erase(b, en - b);
            }
            out = luasrc::ReplaceRange(source, e->begin, e->end, fixed);
            return true;
        }
        case Problem::Kind::UnknownItem:
        {
            std::string value, fixed;
            if (luasrc::SlotValueInBlock(block, p.slot, luasrc::kLacSlots, value) != 1)
                return false;
            SlotValue v = ParseSlot(value);
            const auto c = std::find_if(v.choices.begin(), v.choices.end(), [&](const Choice& x) { return x.name == p.what; });
            if (!v.ok || c == v.choices.end())
                return false;
            v.choices.erase(c);
            const bool done = v.choices.empty() ? luasrc::SetSlotInBlock(block, p.slot, "", fixed, luasrc::kLacSlots)
                                                : luasrc::SetSlotValueInBlock(block, p.slot, FormatSlot(v), fixed, luasrc::kLacSlots);
            if (!done)
                return false;
            out = luasrc::ReplaceRange(source, e->begin, e->end, fixed);
            return true;
        }
        default:
            return false;
        }
    }

    // ---- The item picker -------------------------------------------------------------------------------

    auto IsUnusedItem(const std::string& name) -> bool { return name.find_first_not_of(". ") == std::string::npos; }

    auto Filter(const std::vector<PickItem>& items, const PickFilter& f) -> std::vector<size_t>
    {
        const std::string text = Lower(f.text);
        std::vector<size_t> out;
        for (size_t n = 0; n < items.size(); ++n)
        {
            const PickItem& it = items[n];
            if (f.bag >= 0 && f.bag < 32 && (it.bags & (1u << f.bag)) == 0)
                continue;
            if (f.owned && it.bags == 0)
                continue;
            if (f.job > 0 && f.job < 32 && (it.jobs & (1u << f.job)) == 0)
                continue;
            if (it.level < f.minLevel || it.level > f.maxLevel)
                continue;
            if (f.slot >= 0 && f.slot < 16 && (it.slots & (1u << f.slot)) == 0)
                continue;
            if (!text.empty() && Lower(it.name).find(text) == std::string::npos && Lower(it.desc).find(text) == std::string::npos)
                continue;
            out.push_back(n);
        }
        std::stable_sort(out.begin(), out.end(), [&](size_t a, size_t b) {
            const PickItem &x = items[a], &y = items[b];
            if (f.sort != Sort::Name && x.level != y.level)
                return f.sort == Sort::LevelHigh ? x.level > y.level : x.level < y.level;
            return _stricmp(x.name.c_str(), y.name.c_str()) < 0;
        });
        return out;
    }
} // namespace farplaneui::lacedit
