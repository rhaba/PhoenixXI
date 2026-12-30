/**
 * Farplane UI - Lua source text helpers for the LuAshitacast page. See luasource.hpp.
 */

#include "luasource.hpp"

// Lua (third_party/lua-5.1.5) is compiled as C++ (CMakeLists.txt), so its headers need no extern "C".
#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <vector>

namespace farplaneui::luasrc
{
    namespace
    {
        void SkipSpaces(const std::string& s, size_t& i)
        {
            while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r'))
                ++i;
        }

        // At s[i] == '[': the length of a long bracket opener "[[" / "[==[" (0 if it isn't one).
        auto LongBracketLevel(const std::string& s, size_t i, size_t& open) -> bool
        {
            size_t j = i + 1;
            while (j < s.size() && s[j] == '=')
                ++j;
            if (j < s.size() && s[j] == '[')
            {
                open = j + 1 - i;
                return true;
            }
            return false;
        }

        // Past a long string / comment body starting after its opener of `level` '=' signs.
        auto SkipLongBody(const std::string& s, size_t i, size_t level) -> size_t
        {
            const std::string close = "]" + std::string(level, '=') + "]";
            const size_t at         = s.find(close, i);
            return at == std::string::npos ? s.size() : at + close.size();
        }

        // If s[i] starts a string or comment, the index just past it; otherwise i.
        auto SkipNonCode(const std::string& s, size_t i) -> size_t
        {
            const char c = s[i];
            if (c == '-' && i + 1 < s.size() && s[i + 1] == '-')
            {
                size_t open = 0;
                if (i + 2 < s.size() && s[i + 2] == '[' && LongBracketLevel(s, i + 2, open))
                    return SkipLongBody(s, i + 2 + open, open - 2);
                const size_t nl = s.find('\n', i);
                return nl == std::string::npos ? s.size() : nl; // the newline itself is code (ends statements)
            }
            if (c == '"' || c == '\'')
            {
                size_t j = i + 1;
                while (j < s.size() && s[j] != c && s[j] != '\n')
                {
                    if (s[j] == '\\' && j + 2 < s.size() && s[j + 1] == '\r' && s[j + 2] == '\n')
                        j += 3; // backslash-newline continues the string (CRLF file)
                    else
                        j += (s[j] == '\\' && j + 1 < s.size()) ? 2 : 1;
                }
                return j < s.size() && s[j] == c ? j + 1 : j;
            }
            size_t open = 0;
            if (c == '[' && LongBracketLevel(s, i, open))
                return SkipLongBody(s, i + open, open - 2);
            return i;
        }

        auto LuaQuote(const std::string& s) -> std::string
        {
            std::string o = "\"";
            for (const unsigned char c : s)
            {
                if (c == '\\' || c == '"')
                    o.push_back('\\'), o.push_back(static_cast<char>(c));
                else if (c == '\n' || c == '\r')
                    o.push_back(' ');
                else
                    o.push_back(static_cast<char>(c));
            }
            o.push_back('"');
            return o;
        }

        auto IsEmptyItem(const std::string& s) -> bool
        {
            if (s.empty())
                return true;
            std::string lower = s;
            for (char& c : lower)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return lower == "empty";
        }

    } // namespace

    auto ReplaceRange(const std::string& source, size_t begin, size_t end, const std::string& text) -> std::string
    {
        if (begin > end || end > source.size())
            return source;
        return source.substr(0, begin) + text + source.substr(end);
    }

    auto IsValidUtf8(const std::string& s) -> bool
    {
        size_t i = 0;
        while (i < s.size())
        {
            const auto c = static_cast<unsigned char>(s[i]);
            if (c < 0x80)
            {
                ++i;
                continue;
            }
            // The in-game text box (ImGui, 16-bit characters) keeps U+0000..U+FFFF only: no 4-byte
            // sequences, and no overlong forms or surrogates, which it would rewrite.
            size_t n = 0; // continuation bytes
            if (c >= 0xC2 && c <= 0xDF)
                n = 1;
            else if (c >= 0xE0 && c <= 0xEF)
                n = 2;
            else
                return false;
            if (i + n >= s.size())
                return false;
            const auto c1 = static_cast<unsigned char>(s[i + 1]);
            if ((c == 0xE0 && c1 < 0xA0) || (c == 0xED && c1 >= 0xA0))
                return false;
            for (size_t k = 1; k <= n; ++k)
                if ((static_cast<unsigned char>(s[i + k]) >> 6) != 0x2)
                    return false;
            i += n + 1;
        }
        return true;
    }

    auto CheckLuaSyntax(const std::string& source, const std::string& chunkName) -> std::string
    {
        lua_State* L = luaL_newstate();
        if (L == nullptr)
            return "could not create a Lua state";
        std::string error;
        const std::string name = "@" + chunkName;
        // Lua's loadfile skips a first line starting with '#' (#!...): do the
        // same, keeping the newline so line numbers in errors still match.
        std::string text = source;
        if (!text.empty() && text[0] == '#')
            text.erase(0, std::min(text.find('\n'), text.size()));
        if (luaL_loadbuffer(L, text.data(), text.size(), name.c_str()) != 0)
            error = lua_tostring(L, -1) != nullptr ? lua_tostring(L, -1) : "syntax error";
        lua_close(L);
        return error;
    }

    namespace
    {
        // `block` is "<path> = <value>". True when the value is one { } table with nothing but comments after
        // it; `open` / `close` are its braces. set_combine(...) and other expressions are not tables.
        auto SingleTableValue(const std::string& block, size_t& open, size_t& close) -> bool
        {
            size_t eq = std::string::npos;
            for (size_t i = 0; i < block.size();)
            {
                const size_t skip = SkipNonCode(block, i);
                if (skip != i)
                {
                    i = skip;
                    continue;
                }
                if (block[i] == '=')
                {
                    eq = i;
                    break;
                }
                ++i;
            }
            if (eq == std::string::npos)
                return false;
            size_t i = eq + 1;
            SkipSpaces(block, i);
            if (i >= block.size() || block[i] != '{')
                return false;
            open      = i;
            close     = std::string::npos;
            int depth = 0;
            for (size_t j = i; j < block.size();)
            {
                const size_t skip = SkipNonCode(block, j);
                if (skip != j)
                {
                    j = skip;
                    continue;
                }
                if (block[j] == '{' || block[j] == '(' || block[j] == '[')
                    ++depth;
                else if ((block[j] == '}' || block[j] == ')' || block[j] == ']') && depth > 0)
                {
                    --depth;
                    if (depth == 0 && block[j] == '}')
                    {
                        close = j;
                        break;
                    }
                }
                ++j;
            }
            if (close == std::string::npos)
                return false;
            for (size_t j = close + 1; j < block.size();)
            {
                if (block[j] == ' ' || block[j] == '\t' || block[j] == '\r' || block[j] == '\n')
                {
                    ++j;
                    continue;
                }
                if (block[j] == '-' && j + 1 < block.size() && block[j + 1] == '-')
                {
                    j = SkipNonCode(block, j);
                    continue;
                }
                return false;
            }
            return true;
        }

        // Adds `fields` ("    key=value,\n" lines) before the closing brace of the first table in `out`,
        // putting a comma after the last field when it has none. Edits before the brace can change its
        // position, so it is found again here.
        auto AppendFields(std::string& out, const std::string& fields) -> bool
        {
            size_t brace    = std::string::npos;
            size_t lastCode = std::string::npos; // the last character of code (not a comment or space) before the brace
            int d           = 0;
            for (size_t j = 0; j < out.size();)
            {
                const size_t skip = SkipNonCode(out, j);
                if (skip != j)
                {
                    if (out[j] != '-')
                        lastCode = skip - 1; // a string is code; a comment isn't
                    j = skip;
                    continue;
                }
                if (out[j] == '{')
                    ++d;
                else if (out[j] == '}' && d > 0 && --d == 0)
                {
                    brace = j;
                    break;
                }
                if (!std::isspace(static_cast<unsigned char>(out[j])))
                    lastCode = j;
                ++j;
            }
            if (brace == std::string::npos || lastCode == std::string::npos)
                return false;
            const char last      = out[lastCode];
            const bool needComma = last != '{' && last != ',' && last != ';';
            // A brace on its own line keeps its indent: the fields go in at the start of that line.
            size_t at = brace;
            while (at > 0 && (out[at - 1] == ' ' || out[at - 1] == '\t'))
                --at;
            if (at == 0 || out[at - 1] != '\n')
                at = brace;
            if (needComma) // right after the last field, before any comment that follows it
            {
                out.insert(lastCode + 1, ",");
                ++at;
            }
            out.insert(at, (out[at - 1] != '\n' ? "\n" : "") + fields);
            return true;
        }

        // Windower's names for each equipment slot (GearSwap's statics.lua slot_map), for `aliases`.
        // Without aliases, only the 16 kSetSlotName names (any case): all LuAshitacast reads.
        auto SlotOfKey(const std::string& key, bool aliases = true) -> int
        {
            if (!aliases)
            {
                for (int i = 0; i < 16; ++i)
                    if (key.size() == std::strlen(kSetSlotName[i]) && _stricmp(key.c_str(), kSetSlotName[i]) == 0)
                        return i;
                return -1;
            }
            static const struct
            {
                const char* name;
                int slot;
            } kSlots[] = {{"main", 0}, {"sub", 1}, {"range", 2}, {"ranged", 2}, {"ammo", 3}, {"head", 4}, {"body", 5}, {"hands", 6},
                {"legs", 7}, {"feet", 8}, {"neck", 9}, {"waist", 10}, {"left_ear", 11}, {"ear1", 11}, {"lear", 11}, {"learring", 11},
                {"right_ear", 12}, {"ear2", 12}, {"rear", 12}, {"rearring", 12}, {"left_ring", 13}, {"ring1", 13}, {"lring", 13},
                {"right_ring", 14}, {"ring2", 14}, {"rring", 14}, {"back", 15}};
            std::string k = key;
            for (char& c : k)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            for (const auto& s : kSlots)
                if (k == s.name)
                    return s.slot;
            return -1;
        }

        struct Field
        {
            size_t key{0};           // where the field's name starts
            size_t begin{0}, end{0}; // the value, without surrounding spaces
        };

        // The values of every `name = value` field at the top level of the table [open, close] whose name is one of
        // the names for `slot` (only the 16 main names without `aliases`). A value runs to the next top-level
        // ',' or ';', or the closing brace.
        auto SlotFields(const std::string& block, size_t open, size_t close, int slot, bool aliases = true) -> std::vector<Field>
        {
            std::vector<Field> found;
            int depth = 1;
            for (size_t j = open + 1; j < close;)
            {
                const size_t skip = SkipNonCode(block, j);
                if (skip != j)
                {
                    j = skip;
                    continue;
                }
                const char c = block[j];
                if (c == '{' || c == '(' || c == '[')
                {
                    ++depth;
                    ++j;
                    continue;
                }
                if ((c == '}' || c == ')' || c == ']') && depth > 0)
                {
                    --depth;
                    ++j;
                    continue;
                }
                const bool wordStart = (std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_') &&
                                       (j == 0 || (std::isalnum(static_cast<unsigned char>(block[j - 1])) == 0 && block[j - 1] != '_' && block[j - 1] != '.'));
                if (depth != 1 || !wordStart)
                {
                    ++j;
                    continue;
                }
                size_t k = j;
                while (k < close && (std::isalnum(static_cast<unsigned char>(block[k])) != 0 || block[k] == '_'))
                    ++k;
                const std::string name = block.substr(j, k - j);
                size_t e = k;
                SkipSpaces(block, e);
                if (SlotOfKey(name, aliases) != slot || e >= close || block[e] != '=' || (e + 1 < close && block[e + 1] == '='))
                {
                    j = k;
                    continue;
                }
                ++e;
                SkipSpaces(block, e);
                Field f;
                f.key    = j;
                f.begin  = e;
                int dep  = 0;
                while (e < close)
                {
                    const size_t sk = SkipNonCode(block, e);
                    if (sk != e)
                    {
                        e = sk;
                        continue;
                    }
                    const char v = block[e];
                    if (v == '{' || v == '(' || v == '[')
                        ++dep;
                    else if ((v == '}' || v == ')' || v == ']') && dep > 0)
                        --dep;
                    else if (dep == 0 && (v == ',' || v == ';'))
                        break;
                    ++e;
                }
                f.end = e;
                while (f.end > f.begin && (block[f.end - 1] == ' ' || block[f.end - 1] == '\t' || block[f.end - 1] == '\r' || block[f.end - 1] == '\n'))
                    --f.end;
                if (f.end > f.begin)
                    found.push_back(f);
                j = e;
            }
            return found;
        }
    } // namespace

    namespace
    {
        // [key, end) of one field widened to what removing it should take: the ',' or ';' after it, and the whole
        // line (with a comment after it) when the field is the only thing on its line.
        auto FieldSpan(const std::string& s, size_t key, size_t end) -> std::pair<size_t, size_t>
        {
            size_t k = end;
            while (k < s.size() && (s[k] == ' ' || s[k] == '\t'))
                ++k;
            if (k < s.size() && (s[k] == ',' || s[k] == ';'))
                end = ++k;
            size_t b = key;
            while (b > 0 && (s[b - 1] == ' ' || s[b - 1] == '\t'))
                --b;
            const bool lineStart = b == 0 || s[b - 1] == '\n';
            size_t r = end;
            while (r < s.size() && (s[r] == ' ' || s[r] == '\t' || s[r] == '\r'))
                ++r;
            if (r + 1 < s.size() && s[r] == '-' && s[r + 1] == '-' && SkipNonCode(s, r) <= s.find('\n', r))
                r = std::min(s.find('\n', r), s.size());
            if (lineStart && (r >= s.size() || s[r] == '\n'))
                return {b, r < s.size() ? r + 1 : r};
            // Inside a line: the spaces after it go too, so its neighbours keep one space between them.
            while (end < s.size() && (s[end] == ' ' || s[end] == '\t'))
                ++end;
            return {key, end};
        }
    } // namespace

    auto SetSlotInBlock(const std::string& block, int slot, const std::string& name, std::string& out, const SlotStyle& style) -> bool
    {
        if (slot < 0 || slot >= 16)
            return false;
        size_t open = 0, close = 0;
        if (!SingleTableValue(block, open, close))
            return false;
        const bool clear  = name.empty() || IsEmptyItem(name);
        std::string text  = block;
        const auto at     = SlotFields(block, open, close, slot, style.aliases);
        if (clear && style.clearRemoves)
        {
            // Last first, so earlier offsets hold.
            for (size_t n = at.size(); n-- > 0;)
            {
                const auto span = FieldSpan(text, at[n].key, at[n].end);
                text.erase(span.first, span.second - span.first);
            }
            out = std::move(text);
            return true;
        }
        return SetSlotValueInBlock(block, slot, clear ? std::string("empty") : LuaQuoted(name, style.quote), out, style);
    }

    auto SetSlotValueInBlock(const std::string& block, int slot, const std::string& value, std::string& out, const SlotStyle& style) -> bool
    {
        if (slot < 0 || slot >= 16 || value.empty())
            return false;
        size_t open = 0, close = 0;
        if (!SingleTableValue(block, open, close))
            return false;
        std::string text = block;
        const auto at    = SlotFields(block, open, close, slot, style.aliases);
        if (!at.empty())
        {
            // Every name read for this slot gets the piece, last first so earlier offsets hold.
            for (size_t n = at.size(); n-- > 0;)
                text.replace(at[n].begin, at[n].end - at[n].begin, value);
        }
        else if (!AppendFields(text, std::string(style.indent) + style.names[slot] + style.assign + value + ",\n"))
            return false;
        out = std::move(text);
        return true;
    }

    auto SlotValueInBlock(const std::string& block, int slot, const SlotStyle& style, std::string& value) -> int
    {
        value.clear();
        size_t open = 0, close = 0;
        if (slot < 0 || slot >= 16 || !SingleTableValue(block, open, close))
            return -1;
        const auto at = SlotFields(block, open, close, slot, style.aliases);
        if (at.empty())
            return 0;
        value = block.substr(at.back().begin, at.back().end - at.back().begin);
        return 1;
    }

    auto LuaQuoted(const std::string& s, char quote) -> std::string
    {
        if (quote != '\'')
            return LuaQuote(s);
        std::string o = "'";
        for (const char c : s)
        {
            if (c == '\\' || c == '\'')
                o.push_back('\\'), o.push_back(c);
            else if (c == '\n' || c == '\r')
                o.push_back(' ');
            else
                o.push_back(c);
        }
        o.push_back('\'');
        return o;
    }

    auto SkipLuaNonCode(const std::string& s, size_t i) -> size_t { return i < s.size() ? SkipNonCode(s, i) : i; }

    auto BlockForEditor(const std::string& block, bool crlf, std::string& shown) -> bool
    {
        shown.clear();
        bool exact = true; // a lone CR, a NUL or mixed line ends couldn't be written back the same
        for (size_t i = 0; i < block.size(); ++i)
        {
            if (block[i] == '\r' && i + 1 < block.size() && block[i + 1] == '\n')
                continue;
            if (block[i] == '\r' || block[i] == '\0' || (!crlf && block[i] == '\n' && i > 0 && block[i - 1] == '\r'))
                exact = false;
            shown.push_back(block[i]);
        }
        return exact && IsValidUtf8(shown);
    }

    auto BlockFromEditor(const std::string& shown, bool crlf) -> std::string
    {
        if (!crlf)
            return shown;
        std::string withCr;
        withCr.reserve(shown.size() + shown.size() / 16);
        for (const char ch : shown)
        {
            if (ch == '\n')
                withCr.push_back('\r');
            withCr.push_back(ch);
        }
        return withCr;
    }

    auto StatementSpan(const std::string& source, size_t begin, size_t end) -> std::pair<size_t, size_t>
    {
        if (begin > end || end > source.size())
            return {begin, end};
        size_t b = begin;
        while (b > 0 && source[b - 1] != '\n' && (source[b - 1] == ' ' || source[b - 1] == '\t'))
            --b;
        const bool lineStart = b == 0 || source[b - 1] == '\n';
        size_t k             = end;
        while (k < source.size() && (source[k] == ' ' || source[k] == '\t' || source[k] == '\r'))
            ++k;
        if (k < source.size() && source[k] == ';')
            ++k;
        const size_t after = k;
        while (k < source.size() && (source[k] == ' ' || source[k] == '\t' || source[k] == '\r'))
            ++k;
        if (k + 1 < source.size() && source[k] == '-' && source[k + 1] == '-')
            while (k < source.size() && source[k] != '\n')
                ++k;
        bool restBlank = true;
        for (size_t i = after; i < k; ++i)
            if (source[i] != ' ' && source[i] != '\t' && source[i] != '\r')
                restBlank = false;
        if (lineStart && restBlank)
        {
            if (k < source.size() && source[k] == '\n')
                ++k;
            return {b, k};
        }
        return {begin, after};
    }
} // namespace farplaneui::luasrc
