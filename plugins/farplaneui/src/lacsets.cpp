/**
 * Farplane UI - LuAshitacast profiles: finding and editing gear sets in a profile file. See lacsets.hpp.
 */

#include "lacsets.hpp"

#include "luasource.hpp"

#include <cctype>
#include <cstring>

namespace farplaneui::lacsets
{
    namespace
    {
        using luasrc::SkipLuaNonCode;

        auto IsIdentStart(char c) -> bool { return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_'; }
        auto IsIdentChar(char c) -> bool { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }
        auto IsSpace(char c) -> bool { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

        auto SameNoCase(const std::string& a, const std::string& b) -> bool
        {
            return a.size() == b.size() && _stricmp(a.c_str(), b.c_str()) == 0;
        }

        // Past spaces, newlines and comments from i (stops at `end`).
        auto SkipBlank(const std::string& s, size_t i, size_t end) -> size_t
        {
            while (i < end)
            {
                if (IsSpace(s[i]))
                    ++i;
                else if (s[i] == '-' && i + 1 < end && s[i + 1] == '-')
                    i = SkipLuaNonCode(s, i);
                else
                    break;
            }
            return std::min(i, end);
        }

        // Past spaces and tabs on one line.
        auto SkipInline(const std::string& s, size_t i) -> size_t
        {
            while (i < s.size() && (s[i] == ' ' || s[i] == '\t'))
                ++i;
            return i;
        }

        // The word `w` at s[i], not part of a longer name or a field (x.local).
        auto WordAt(const std::string& s, size_t i, const char* w) -> bool
        {
            const size_t n = std::strlen(w);
            if (i + n > s.size() || s.compare(i, n, w) != 0)
                return false;
            if (i > 0 && (IsIdentChar(s[i - 1]) || s[i - 1] == '.' || s[i - 1] == ':'))
                return false;
            return i + n >= s.size() || !IsIdentChar(s[i + n]);
        }

        auto LineOf(const std::string& s, size_t at) -> int
        {
            int line = 1;
            for (size_t i = 0; i < at && i < s.size(); ++i)
                line += s[i] == '\n' ? 1 : 0;
            return line;
        }

        // The '}' that closes the '{' at `open` (kNone if it never closes).
        auto MatchBrace(const std::string& s, size_t open) -> size_t
        {
            int depth = 0;
            for (size_t i = open; i < s.size();)
            {
                const size_t skip = SkipLuaNonCode(s, i);
                if (skip != i)
                {
                    i = skip;
                    continue;
                }
                if (s[i] == '{')
                    ++depth;
                else if (s[i] == '}' && --depth == 0)
                    return i;
                ++i;
            }
            return kNone;
        }

        // A quoted string at s[i] ('...' or "..."): its value and the index past it.
        auto ReadQuoted(const std::string& s, size_t& i, std::string& out) -> bool
        {
            const char q = s[i];
            if (q != '"' && q != '\'')
                return false;
            out.clear();
            size_t j = i + 1;
            while (j < s.size() && s[j] != q)
            {
                if (s[j] == '\n')
                    return false;
                if (s[j] == '\\' && j + 1 < s.size())
                    ++j;
                out.push_back(s[j++]);
            }
            if (j >= s.size())
                return false;
            i = j + 1;
            return true;
        }

        // A key at s[i]: `name` or ['name'] / ["name"]. Sets `i` past it.
        auto ReadKey(const std::string& s, size_t& i, std::string& key) -> bool
        {
            if (i < s.size() && IsIdentStart(s[i]))
            {
                const size_t a = i;
                while (i < s.size() && IsIdentChar(s[i]))
                    ++i;
                key = s.substr(a, i - a);
                return true;
            }
            if (i + 1 < s.size() && s[i] == '[' && s[i + 1] != '[' && s[i + 1] != '=')
            {
                size_t j = SkipInline(s, i + 1);
                if (j >= s.size() || !ReadQuoted(s, j, key))
                    return false;
                j = SkipInline(s, j);
                if (j >= s.size() || s[j] != ']')
                    return false;
                i = j + 1;
                return true;
            }
            return false;
        }

        // A single '=' at s[i] (not '==').
        auto AssignAt(const std::string& s, size_t i) -> bool { return i < s.size() && s[i] == '=' && (i + 1 >= s.size() || s[i + 1] != '='); }

        // The end of a field's value from `v`: the next ',' or ';' outside brackets, or `close`. Trailing blanks
        // aren't part of it.
        auto ValueEnd(const std::string& s, size_t v, size_t close) -> size_t
        {
            int depth     = 0;
            size_t last   = v;
            for (size_t i = v; i < close;)
            {
                const size_t skip = SkipLuaNonCode(s, i);
                if (skip != i)
                {
                    if (s[i] != '-')
                        last = skip; // a string is part of the value; a comment isn't
                    i = skip;
                    continue;
                }
                const char c = s[i];
                if (c == '{' || c == '(' || c == '[')
                    ++depth;
                else if ((c == '}' || c == ')' || c == ']') && depth > 0)
                    --depth;
                else if (depth == 0 && (c == ',' || c == ';'))
                    break;
                if (!IsSpace(c))
                    last = i + 1;
                ++i;
            }
            return last;
        }

        // The end of an assignment's expression from `v`: the end of its line, a ';' or a comment, outside brackets.
        auto ExpressionEnd(const std::string& s, size_t v) -> size_t
        {
            int depth   = 0;
            size_t last = v;
            bool any    = false;
            for (size_t i = v; i < s.size();)
            {
                const size_t skip = SkipLuaNonCode(s, i);
                if (skip != i)
                {
                    const bool comment = s[i] == '-';
                    if (comment && depth == 0 && any)
                        break;
                    if (!comment)
                        last = skip, any = true;
                    i = skip;
                    continue;
                }
                const char c = s[i];
                if (depth == 0 && any && (c == '\n' || c == ';'))
                    break;
                if (c == '{' || c == '(' || c == '[')
                    ++depth;
                else if ((c == '}' || c == ')' || c == ']') && depth > 0)
                    --depth;
                if (!IsSpace(c))
                    last = i + 1, any = true;
                ++i;
            }
            return last;
        }

        struct Field
        {
            std::string key;              // "" for a positional value
            size_t begin{0};              // the key (or the value when positional)
            size_t value{0}, end{0};      // the value, without surrounding blanks
        };

        // The fields at the top level of the table whose braces are at `open` and `close`.
        auto TopFields(const std::string& s, size_t open, size_t close) -> std::vector<Field>
        {
            std::vector<Field> out;
            size_t i = open + 1;
            while (i < close)
            {
                i = SkipBlank(s, i, close);
                if (i >= close)
                    break;
                Field f;
                f.begin = i;
                size_t j = i;
                std::string key;
                if (ReadKey(s, j, key))
                {
                    const size_t e = SkipBlank(s, j, close);
                    if (AssignAt(s, e))
                    {
                        f.key   = key;
                        f.value = SkipBlank(s, e + 1, close);
                    }
                }
                if (f.key.empty())
                    f.value = i;
                f.end = ValueEnd(s, f.value, close);
                out.push_back(f);
                // Past the value and its separator.
                size_t k = f.end;
                int depth = 0;
                while (k < close)
                {
                    const size_t skip = SkipLuaNonCode(s, k);
                    if (skip != k)
                    {
                        k = skip;
                        continue;
                    }
                    if (s[k] == '{' || s[k] == '(' || s[k] == '[')
                        ++depth;
                    else if ((s[k] == '}' || s[k] == ')' || s[k] == ']') && depth > 0)
                        --depth;
                    else if (depth == 0 && (s[k] == ',' || s[k] == ';'))
                        break;
                    ++k;
                }
                i = k + 1;
            }
            return out;
        }

        auto IsSlotName(const std::string& key) -> bool
        {
            for (const char* n : luasrc::kLacSlotName)
                if (SameNoCase(key, n))
                    return true;
            return false;
        }

        // A table value of fields that are tables, none of them a slot: a group of sets.
        auto IsGroup(const std::string& s, size_t open, size_t close) -> bool
        {
            bool tables = false;
            for (const auto& f : TopFields(s, open, close))
            {
                if (f.key.empty() || IsSlotName(f.key) || SameNoCase(f.key, "BaseSet"))
                    return false;
                if (f.value < close && s[f.value] == '{')
                    tables = true;
            }
            return tables;
        }

        void Collect(const std::string& s, size_t open, size_t close, const std::string& prefix, int depth, std::vector<Entry>& out)
        {
            for (const auto& f : TopFields(s, open, close))
            {
                if (f.key.empty())
                    continue;
                const std::string name = prefix + f.key;
                if (f.value < f.end && s[f.value] == '{' && depth < 4)
                {
                    const size_t c = MatchBrace(s, f.value);
                    if (c != kNone && c < f.end && IsGroup(s, f.value, c))
                    {
                        Collect(s, f.value, c, name + ".", depth + 1, out);
                        continue;
                    }
                }
                out.push_back(Entry{name, f.begin, f.end, LineOf(s, f.begin), true});
            }
        }

        // The table forms /lac addset looks for, in its order: "local sets", "local Sets", "profile.Sets".
        // At code position i: which one starts here (-1 none), and the opening brace.
        auto TableStartAt(const std::string& s, size_t i, size_t& brace) -> int
        {
            int kind = -1;
            size_t j = i;
            if (WordAt(s, i, "local"))
            {
                j = SkipBlank(s, i + 5, s.size());
                if (WordAt(s, j, "sets"))
                    kind = 0;
                else if (WordAt(s, j, "Sets"))
                    kind = 1;
                else
                    return -1;
                j += 4;
            }
            else if (WordAt(s, i, "profile"))
            {
                j = SkipBlank(s, i + 7, s.size());
                if (j >= s.size() || s[j] != '.')
                    return -1;
                j = SkipBlank(s, j + 1, s.size());
                if (s.compare(j, 4, "Sets") != 0 || (j + 4 < s.size() && IsIdentChar(s[j + 4])))
                    return -1;
                kind = 2;
                j += 4;
            }
            else
                return -1;
            j = SkipBlank(s, j, s.size());
            if (!AssignAt(s, j))
                return -1;
            j = SkipBlank(s, j + 1, s.size());
            if (j < s.size() && s[j] == 'T' && (j + 1 >= s.size() || !IsIdentChar(s[j + 1])))
                j = SkipBlank(s, j + 1, s.size());
            if (j >= s.size() || s[j] != '{')
                return -1;
            brace = j;
            return kind;
        }

        // The name a file's sets table is reached by, for assignments after it: the local it is declared as.
        auto TableLocal(const std::string& s, const Table& t) -> std::string
        {
            for (size_t i = 0; i < t.open;)
            {
                const size_t skip = SkipLuaNonCode(s, i);
                if (skip != i)
                {
                    i = skip;
                    continue;
                }
                size_t brace = kNone;
                const int kind = TableStartAt(s, i, brace);
                if (kind >= 0 && brace == t.open)
                    return kind == 0 ? "sets" : kind == 1 ? "Sets" : "";
                ++i;
            }
            return "";
        }

        // Assignments to a set after `from`: `<base>.Name = ...`, `<base>['Name'] = ...` (more keys for a group's
        // set), where base is the table's local or profile.Sets. Names joined with dots.
        auto Assignments(const std::string& s, size_t from, const std::string& local) -> std::vector<Entry>
        {
            std::vector<Entry> out;
            for (size_t i = from; i < s.size();)
            {
                const size_t skip = SkipLuaNonCode(s, i);
                if (skip != i)
                {
                    i = skip;
                    continue;
                }
                size_t j = kNone;
                if (!local.empty() && WordAt(s, i, local.c_str()))
                    j = i + local.size();
                else if (WordAt(s, i, "profile"))
                {
                    size_t k = SkipInline(s, i + 7);
                    if (k < s.size() && s[k] == '.')
                    {
                        k = SkipInline(s, k + 1);
                        if (s.compare(k, 4, "Sets") == 0 && (k + 4 >= s.size() || !IsIdentChar(s[k + 4])))
                            j = k + 4;
                    }
                }
                if (j == kNone)
                {
                    ++i;
                    continue;
                }
                std::string name;
                for (;;)
                {
                    size_t k = SkipInline(s, j);
                    std::string key;
                    if (k < s.size() && s[k] == '.')
                    {
                        k = SkipInline(s, k + 1);
                        if (k >= s.size() || !IsIdentStart(s[k]) || !ReadKey(s, k, key))
                            break;
                    }
                    else if (k < s.size() && s[k] == '[')
                    {
                        if (!ReadKey(s, k, key))
                            break;
                    }
                    else
                        break;
                    name += (name.empty() ? "" : ".") + key;
                    j = k;
                }
                const size_t e = SkipInline(s, j);
                if (!name.empty() && AssignAt(s, e))
                {
                    const size_t v   = SkipInline(s, e + 1);
                    const size_t end = ExpressionEnd(s, v);
                    out.push_back(Entry{name, i, end, LineOf(s, i), false});
                    i = end;
                    continue;
                }
                i = std::max(j, i + 1);
            }
            return out;
        }

        // The last of `list` named `name`: the same case first, then any case.
        auto Pick(const std::vector<Entry>& list, const std::string& name, Entry& out) -> bool
        {
            for (int pass = 0; pass < 2; ++pass)
                for (size_t n = list.size(); n-- > 0;)
                    if (pass == 0 ? list[n].name == name : SameNoCase(list[n].name, name))
                    {
                        out = list[n];
                        return true;
                    }
            return false;
        }
    } // namespace

    auto FindSetsTable(const std::string& s) -> Table
    {
        size_t first[3] = {kNone, kNone, kNone};
        for (size_t i = 0; i < s.size();)
        {
            const size_t skip = SkipLuaNonCode(s, i);
            if (skip != i)
            {
                i = skip;
                continue;
            }
            size_t brace   = kNone;
            const int kind = TableStartAt(s, i, brace);
            if (kind >= 0 && first[kind] == kNone)
                first[kind] = brace;
            ++i;
        }
        Table t;
        for (const size_t open : first)
        {
            if (open == kNone)
                continue;
            const size_t close = MatchBrace(s, open);
            if (close == kNone)
                continue;
            t.open  = open;
            t.close = close;
            t.line  = LineOf(s, open);
            break;
        }
        return t;
    }

    auto ListEntries(const std::string& source, const Table& table) -> std::vector<Entry>
    {
        std::vector<Entry> out;
        if (table.open == kNone || table.close == kNone || table.close >= source.size())
            return out;
        Collect(source, table.open, table.close, "", 0, out);
        return out;
    }

    auto FindSet(const std::string& source, const std::string& name, Entry& out) -> bool
    {
        const Table t = FindSetsTable(source);
        if (t.open == kNone)
            return false;
        if (Pick(Assignments(source, t.close + 1, TableLocal(source, t)), name, out))
            return true;
        return Pick(ListEntries(source, t), name, out);
    }

    auto ValidName(const std::string& name) -> bool
    {
        if (name.empty() || name.size() > 48)
            return false;
        bool start = true;
        for (const char c : name)
        {
            if (c == '.')
            {
                if (start)
                    return false;
                start = true;
                continue;
            }
            if (start ? !IsIdentStart(c) : !IsIdentChar(c))
                return false;
            start = false;
        }
        return !start;
    }

    auto FormatEntry(const std::string& name, const std::string slots[16], const std::string& indent) -> std::string
    {
        // The equipment screen's order, as /lac addset writes by default (AddSetEquipScreenOrder).
        constexpr int kOrder[16] = {0, 1, 2, 3, 4, 9, 11, 12, 5, 6, 13, 14, 15, 10, 7, 8};
        bool ident = !name.empty() && IsIdentStart(name[0]);
        for (const char c : name)
            ident = ident && IsIdentChar(c);
        std::string o = indent + (ident ? name : "[" + luasrc::LuaQuoted(name, '\'') + "]") + " = {\n";
        for (const int slot : kOrder)
            if (!slots[slot].empty())
                o += indent + "    " + luasrc::kLacSlotName[slot] + " = " + luasrc::LuaQuoted(slots[slot], '\'') + ",\n";
        o += indent + "},";
        return o;
    }

    auto InsertEntry(const std::string& source, const std::string& name, const std::string slots[16], std::string& out) -> bool
    {
        if (name.find('.') != std::string::npos)
            return false;
        const Table t = FindSetsTable(source);
        if (t.open == kNone)
            return false;
        // After the last code character inside the table (a comment there stays where it is).
        size_t last = t.open;
        for (size_t i = t.open + 1; i < t.close;)
        {
            const size_t skip = SkipLuaNonCode(source, i);
            if (skip != i)
            {
                if (source[i] != '-')
                    last = skip - 1;
                i = skip;
                continue;
            }
            if (!IsSpace(source[i]))
                last = i;
            ++i;
        }
        const bool comma = last != t.open && source[last] != ',' && source[last] != ';';
        const bool crlf  = source.find("\r\n") != std::string::npos;
        std::string add  = std::string(comma ? "," : "") + "\n" + FormatEntry(name, slots, "    ");
        if (crlf)
            add = luasrc::BlockFromEditor(add, true);
        out = source.substr(0, last + 1) + add + source.substr(last + 1);
        return true;
    }

    auto RemoveEntry(const std::string& s, const Entry& e) -> std::string
    {
        if (e.begin > e.end || e.end > s.size())
            return s;
        if (!e.field)
        {
            const auto span = luasrc::StatementSpan(s, e.begin, e.end);
            return luasrc::ReplaceRange(s, span.first, span.second, "");
        }
        size_t end = SkipInline(s, e.end);
        if (end < s.size() && (s[end] == ',' || s[end] == ';'))
            ++end;
        else
            end = e.end;
        size_t b = e.begin;
        while (b > 0 && (s[b - 1] == ' ' || s[b - 1] == '\t'))
            --b;
        size_t r = end;
        while (r < s.size() && (s[r] == ' ' || s[r] == '\t' || s[r] == '\r'))
            ++r;
        if (r + 1 < s.size() && s[r] == '-' && s[r + 1] == '-' && SkipLuaNonCode(s, r) <= s.find('\n', r))
            r = std::min(s.find('\n', r), s.size());
        if ((b == 0 || s[b - 1] == '\n') && (r >= s.size() || s[r] == '\n'))
            return s.substr(0, b) + (r < s.size() ? s.substr(r + 1) : std::string());
        // Inside a line: the spaces after it go too, so its neighbours keep one space between them.
        end = SkipInline(s, end);
        return s.substr(0, e.begin) + s.substr(end);
    }

    auto MergeWorn(const std::string& block, const std::string worn[16], std::string& out) -> bool
    {
        std::string text = block;
        for (int slot = 0; slot < 16; ++slot)
        {
            if (worn[slot].empty())
                continue;
            std::string value;
            const int has = luasrc::SlotValueInBlock(text, slot, luasrc::kLacSlots, value);
            if (has < 0)
                return false;
            if (has == 1 && value != "''" && value != "\"\"")
                continue;
            if (!luasrc::SetSlotInBlock(text, slot, worn[slot], text, luasrc::kLacSlots))
                return false;
        }
        out = std::move(text);
        return true;
    }

    auto SetSlot(const std::string& block, int slot, const std::string& name, std::string& out) -> bool
    {
        return luasrc::SetSlotInBlock(block, slot, name, out, luasrc::kLacSlots);
    }
} // namespace farplaneui::lacsets
