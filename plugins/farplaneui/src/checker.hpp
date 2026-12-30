#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace farplaneui::checker
{
    // The check line from the Ashita checker addon (atom0s & Lolwutt): difficulty, level, and
    // evasion/defense. Color bytes are the game's 0x1E / 0x1F escapes. An empty result is not a check.
    struct Hit
    {
        uint32_t id;
        const char* text;
    };

    inline constexpr Hit kTypes[] = {
        {0x40, "\x1E\x02" "too weak to be worthwhile"},
        {0x41, "\x1E\x02" "like incredibly easy prey"},
        {0x42, "\x1E\x02" "like easy prey"},
        {0x43, "\x1E\x66" "like a decent challenge"},
        {0x44, "\x1E\x08" "like an even match"},
        {0x45, "\x1E\x44" "tough"},
        {0x46, "\x1E\x4C" "very tough"},
        {0x47, "\x1E\x4C" "incredibly tough"},
    };
    inline constexpr Hit kConditions[] = {
        {0xAA, "\x1F\xC8" "(" "\x1F\x82" "High Evasion, High Defense" "\x1F\xC8" ")"},
        {0xAB, "\x1F\xC8" "(" "\x1F\x82" "High Evasion" "\x1F\xC8" ")"},
        {0xAC, "\x1F\xC8" "(" "\x1F\x82" "High Evasion, Low Defense" "\x1F\xC8" ")"},
        {0xAD, "\x1F\xC8" "(" "\x1F\x82" "High Defense" "\x1F\xC8" ")"},
        {0xAE, ""},
        {0xAF, "\x1F\xC8" "(" "\x1F\x82" "Low Defense" "\x1F\xC8" ")"},
        {0xB0, "\x1F\xC8" "(" "\x1F\x82" "Low Evasion, High Defense" "\x1F\xC8" ")"},
        {0xB1, "\x1F\xC8" "(" "\x1F\x82" "Low Evasion" "\x1F\xC8" ")"},
        {0xB2, "\x1F\xC8" "(" "\x1F\x82" "Low Evasion, Low Defense" "\x1F\xC8" ")"},
    };

    template <size_t N>
    inline auto Find(const Hit (&table)[N], uint32_t id) -> const char*
    {
        for (const Hit& hit : table)
            if (hit.id == id)
                return hit.text;
        return nullptr;
    }

    // Packet level wins. A level of 0 or less uses the widescan level when one was stored for that index.
    inline auto ResolvedLevel(int32_t packetLevel, bool scanned, int scanLevel) -> int32_t
    {
        return packetLevel <= 0 && scanned ? scanLevel : packetLevel;
    }

    inline auto Format(int32_t level, uint32_t type, uint32_t condition, std::string_view name) -> std::string
    {
        if (name.empty())
            return {};
        const char* how = Find(kTypes, type);
        const char* cond = Find(kConditions, condition);
        if (condition == 0xF9)
            how = cond = "";
        else if (how == nullptr || cond == nullptr)
            return {};

        std::string line;
        line += "\x1F\xC8" "[";
        line += "\x1E\x52" "checker";
        line += "\x1F\xC8" "] ";
        line += "\x1F\x82";
        line.append(name);
        line += "\x1E\x52" "\x81\xA8";
        line += "\x1F\x82" " ";
        line += "\x1F\xC8" "(Lv. ";
        line += "\x1E\x52";
        if (condition == 0xF9)
        {
            line += level > 0 ? std::to_string(level) : "???";
            line += "\x1F\xC8" ") ";
            line += "\x1E\x05" "Impossible to gauge!";
            return line;
        }
        line += std::to_string(level);
        line += "\x1F\xC8" ") ";
        line += "\x1F\x82" "Seems ";
        line += how;
        line += "\x1F\x82" ". ";
        line += cond;
        return line;
    }

    // The game's own line for a check that already has ours ("The Huge Hornet seems like easy prey."). The next such line
    // about that monster is taken, once, and only just after the check: a line in another wording stays.
    class GameLine
    {
        std::string name_; // lower case; empty when none is expected
        uint64_t until_{0};
        static constexpr uint64_t kWaitMs = 2000;

        static auto Lower(std::string_view text) -> std::string
        {
            std::string out(text);
            for (char& c : out)
                if (c >= 'A' && c <= 'Z')
                    c = static_cast<char>(c - 'A' + 'a');
            return out;
        }

    public:
        void Expect(std::string_view name, uint64_t nowMs)
        {
            name_  = Lower(name);
            until_ = nowMs + kWaitMs;
        }
        auto Takes(std::string_view line, uint64_t nowMs) -> bool
        {
            if (name_.empty())
                return false;
            if (nowMs > until_)
            {
                name_.clear();
                return false;
            }
            const std::string text = Lower(line);
            const bool check = text.find("seem") != std::string::npos || text.find("impossible to gauge") != std::string::npos;
            if (!check || text.find(name_) == std::string::npos)
                return false;
            name_.clear();
            return true;
        }
    };
}
