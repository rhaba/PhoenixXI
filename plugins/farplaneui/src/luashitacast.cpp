/**
 * Farplane UI - LuAshitacast report, chat lines, commands and profile list (see luashitacast.hpp).
 */
#include "luashitacast.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>

namespace farplaneui::lac
{
    namespace
    {
        constexpr size_t kMaxFileName    = 128;
        constexpr size_t kMaxForward     = 200; // well inside what one chat command carries
        constexpr int kMaxSets           = 100000;
        constexpr std::string_view kChatPrefix = "[LuAshitacast] ";

        auto IsControl(unsigned char c) -> bool { return c < 0x20 || c == 0x7F; }
        auto HasControl(std::string_view s) -> bool
        {
            return std::any_of(s.begin(), s.end(), [](char c) { return IsControl(static_cast<unsigned char>(c)); });
        }
        auto Lower(std::string_view s) -> std::string
        {
            std::string out(s);
            for (char& c : out)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return out;
        }
        auto EqualNoCase(std::string_view a, std::string_view b) -> bool { return a.size() == b.size() && Lower(a) == Lower(b); }
        auto EndsWithNoCase(std::string_view s, std::string_view tail) -> bool
        {
            return s.size() >= tail.size() && EqualNoCase(s.substr(s.size() - tail.size()), tail);
        }
        auto Trim(std::string_view s) -> std::string_view
        {
            while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front())) != 0)
                s.remove_prefix(1);
            while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())) != 0)
                s.remove_suffix(1);
            return s;
        }
        auto ParseBool(std::string_view v, bool& out) -> bool
        {
            if (v == "1")
                out = true;
            else if (v == "0")
                out = false;
            else
                return false;
            return true;
        }
        auto ParseLocks(std::string_view v, std::array<bool, kSlotCount>& out) -> bool
        {
            if (v.size() != kSlotCount)
                return false;
            for (size_t i = 0; i < kSlotCount; ++i)
            {
                if (v[i] != '0' && v[i] != '1')
                    return false;
                out[i] = v[i] == '1';
            }
            return true;
        }
        // One "key=value" line into the report. False: a known key with a value that can't be right.
        auto ApplyField(Report& r, std::string_view key, std::string_view value) -> bool
        {
            if (key == "version")
                r.version = std::string(value);
            else if (key == "loaded")
                return ParseBool(value, r.profileLoaded);
            else if (key == "path")
                r.profilePath = std::string(value);
            else if (key == "name")
                r.profileName = std::string(value);
            else if (key == "sets")
            {
                int n = 0;
                const auto res = std::from_chars(value.data(), value.data() + value.size(), n);
                if (res.ec != std::errc() || res.ptr != value.data() + value.size() || n < 0 || n > kMaxSets)
                    return false;
                r.sets = n;
            }
            else if (key == "debug")
                return ParseBool(value, r.debug);
            else if (key == "safecall")
                return ParseBool(value, r.safeCall);
            else if (key == "addset")
                return ParseBool(value, r.allowAddSet);
            else if (key == "locked")
                return ParseLocks(value, r.locked);
            else if (key == "addon")
                r.addon = std::string(value);
            // Any other key is from a newer probe: ignored, so the format can grow.
            return true;
        }
        // A bare name LuAshitacast's argument split keeps whole, and that stays inside its profile folders.
        auto IsBareFileName(std::string_view file) -> bool
        {
            if (file.empty() || file.size() > kMaxFileName || file == "." || file == "..")
                return false;
            for (const char ch : file)
            {
                const auto c = static_cast<unsigned char>(ch);
                if (IsControl(c) || c == ' ' || c == '"' || c == '\\' || c == '/' || c == ':')
                    return false;
            }
            return true;
        }
    } // namespace

    auto ParseReport(std::string_view text) -> std::optional<Report>
    {
        if (text.size() > kMaxReportBytes)
            return std::nullopt;
        // The raised buffer may carry a trailing NUL.
        while (!text.empty() && text.back() == '\0')
            text.remove_suffix(1);
        Report r;
        bool first = true;
        while (!text.empty())
        {
            const size_t nl = text.find('\n');
            std::string_view line = text.substr(0, nl);
            text = nl == std::string_view::npos ? std::string_view() : text.substr(nl + 1);
            if (!line.empty() && line.back() == '\r')
                line.remove_suffix(1);
            if (first)
            {
                if (line != kReportHeader)
                    return std::nullopt;
                first = false;
                continue;
            }
            if (line.empty())
                continue;
            const size_t eq = line.find('=');
            if (eq == std::string_view::npos || HasControl(line))
                return std::nullopt;
            if (!ApplyField(r, line.substr(0, eq), line.substr(eq + 1)))
                return std::nullopt;
        }
        if (first)
            return std::nullopt;
        return r;
    }

    auto StripColours(std::string_view line) -> std::string
    {
        std::string out;
        out.reserve(line.size());
        for (size_t i = 0; i < line.size(); ++i)
        {
            const auto c = static_cast<unsigned char>(line[i]);
            if (c == 0x1E || c == 0x1F || c == 0x7F)
            {
                ++i; // the byte after it is the colour / control argument
                continue;
            }
            out.push_back(line[i]);
        }
        return out;
    }

    auto ReadChatLine(std::string_view raw) -> ChatLine
    {
        const std::string clean = StripColours(raw);
        std::string_view s(clean);
        if (s.substr(0, kChatPrefix.size()) != kChatPrefix)
            return {};
        s.remove_prefix(kChatPrefix.size());
        // LuAshitacast's own wording (state.lua, config.lua, commandhandlers.lua).
        struct Pattern
        {
            std::string_view start;
            ChatKind kind;
        };
        constexpr Pattern kPatterns[] = {
            {"Loaded profile: ", ChatKind::Loaded},
            {"Failed to load profile: ", ChatKind::LoadFailed},
            {"Profile not found matching: ", ChatKind::NotFound},
            {"Error in profile function: ", ChatKind::ProfileError},
            {"Error in execute: ", ChatKind::ProfileError},
        };
        for (const auto& p : kPatterns)
            if (s.substr(0, p.start.size()) == p.start)
                return {p.kind, std::string(Trim(s.substr(p.start.size())))};
        if (Trim(s) == "Profile unloaded.")
            return {ChatKind::Unloaded, {}};
        return {ChatKind::Other, std::string(Trim(s))};
    }

    auto AddonVersion(std::string_view src) -> std::string
    {
        const size_t at = src.find("addon.version");
        if (at == std::string_view::npos)
            return {};
        size_t i = src.find('=', at);
        if (i == std::string_view::npos)
            return {};
        ++i;
        while (i < src.size() && (src[i] == ' ' || src[i] == '\t'))
            ++i;
        if (i >= src.size() || (src[i] != '\'' && src[i] != '"'))
            return {};
        const char quote = src[i];
        const size_t end = src.find(quote, i + 1);
        constexpr size_t kMaxVersion = 32;
        if (end == std::string_view::npos || end - i - 1 > kMaxVersion)
            return {};
        const std::string_view v = src.substr(i + 1, end - i - 1);
        return HasControl(v) ? std::string() : std::string(v);
    }

    auto LoadCommand(std::string_view file) -> std::string
    {
        return IsBareFileName(file) ? "/lac load " + std::string(file) : std::string();
    }

    auto SlotCommand(size_t slot, bool lock) -> std::string
    {
        if (slot >= kSlotCount)
            return {};
        return std::string(lock ? "/lac disable " : "/lac enable ") + kSlots[slot];
    }

    auto ForwardCommand(std::string_view text) -> std::string
    {
        text = Trim(text);
        if (text.empty() || text.size() > kMaxForward || HasControl(text))
            return {};
        return "/lac fwd " + std::string(text);
    }

    auto ProbeCommand(std::string_view path) -> std::string
    {
        if (path.empty() || path.size() > 1024 || HasControl(path))
            return {};
        // A Lua long string [==[ ... ]==] whose closing bracket can't appear in the path, nor be completed by its last ']'.
        constexpr int kMaxLevel = 8;
        for (int level = 0; level <= kMaxLevel; ++level)
        {
            const std::string eq(static_cast<size_t>(level), '=');
            const std::string close = "]" + eq + "]";
            const std::string joined = std::string(path) + close;
            if (joined.find(close) == path.size())
                return "/lac exec dofile([" + eq + "[" + std::string(path) + close + ")";
        }
        return {};
    }

    auto AllowAddSetCommand(bool allow) -> std::string
    {
        return allow ? "/lac exec gSettings.AllowAddSet = true" : "/lac exec gSettings.AllowAddSet = false";
    }

    auto DebugCommand(bool on) -> std::string { return on ? "/lac debug on" : "/lac debug off"; }

    auto AddSetCommand(std::string_view setName) -> std::string
    {
        // commandhandlers.lua: letters, digits and underscores; not starting with a digit or an underscore.
        if (setName.empty() || setName.size() > 32 || setName.front() == '_' || std::isdigit(static_cast<unsigned char>(setName.front())) != 0)
            return {};
        for (const char c : setName)
            if (std::isalnum(static_cast<unsigned char>(c)) == 0 && c != '_')
                return {};
        return "/lac addset " + std::string(setName);
    }

    auto EquipSetCommand(std::string_view setName) -> std::string
    {
        if (setName.empty() || setName.size() > 64 || HasControl(setName))
            return {};
        for (const char c : setName)
            if (c == ' ' || c == '\t' || c == '"')
                return {};
        return "/lac set " + std::string(setName);
    }

    auto ListProfiles(const std::vector<std::string>& characterFiles, const std::vector<std::string>& rootFiles, std::string_view player,
                      std::string_view job) -> std::vector<Profile>
    {
        const auto byName = [](const Profile& a, const Profile& b) { return Lower(a.file) < Lower(b.file); };
        const auto collect = [](const std::vector<std::string>& files, bool character) {
            std::vector<Profile> out;
            for (const auto& f : files)
            {
                if (!EndsWithNoCase(f, ".lua") || !IsBareFileName(f))
                    continue;
                const bool dup = std::any_of(out.begin(), out.end(), [&](const Profile& p) { return EqualNoCase(p.file, f); });
                if (!dup)
                    out.push_back(Profile{f, character, false, false});
            }
            return out;
        };
        std::vector<Profile> mine  = collect(characterFiles, true);
        std::vector<Profile> above = collect(rootFiles, false);
        std::sort(mine.begin(), mine.end(), byName);
        std::sort(above.begin(), above.end(), byName);

        bool autoFound = false;
        if (!job.empty())
        {
            const std::string jobFile = std::string(job) + ".lua";
            for (auto& p : mine)
                if (EqualNoCase(p.file, jobFile))
                    p.autoLoad = autoFound = true;
        }
        const std::string playerFile = std::string(player) + "_" + std::string(job) + ".lua";
        for (auto& p : above)
        {
            p.shadowed = std::any_of(mine.begin(), mine.end(), [&](const Profile& m) { return EqualNoCase(m.file, p.file); });
            if (!autoFound && !player.empty() && !job.empty() && !p.shadowed && EqualNoCase(p.file, playerFile))
                p.autoLoad = autoFound = true;
        }
        mine.insert(mine.end(), above.begin(), above.end());
        return mine;
    }
} // namespace farplaneui::lac
