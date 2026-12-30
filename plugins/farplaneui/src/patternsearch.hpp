#pragma once
// Finds byte patterns ("A1????????85C0": hex, ?? is any byte) in the game's code, and remembers the answers.
//
// Every panel used to search for itself, byte by byte through 12 MB: 71 searches, a 0.2 s freeze each time FarplaneUI
// loaded. Panels ask gamecode.hpp, which holds the one Finder.
// Headless: tools/test_patternsearch.cpp includes this without Ashita.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace farplaneui::patternsearch
{
    class Pattern
    {
    public:
        // Not valid for an odd length, anything but hex and ??, or no fixed byte at all.
        explicit Pattern(std::string_view text)
        {
            if (text.size() % 2 != 0)
                return;
            for (size_t i = 0; i < text.size(); i += 2)
            {
                const bool any = text[i] == '?' && text[i + 1] == '?';
                const int hi = Digit(text[i]), lo = Digit(text[i + 1]);
                if (!any && (hi < 0 || lo < 0))
                {
                    bytes_.clear();
                    return;
                }
                bytes_.push_back(any ? uint8_t{0} : static_cast<uint8_t>(hi * 16 + lo));
                fixed_.push_back(!any);
            }
            // Search for the byte x86 code has least of, then compare the rest there.
            int best = 1000;
            for (size_t i = 0; i < bytes_.size(); ++i)
                if (fixed_[i] && Common(bytes_[i]) < best)
                    best = Common(bytes_[i]), anchor_ = i;
            if (best == 1000)
                bytes_.clear();
        }

        auto Valid(void) const -> bool { return !bytes_.empty(); }
        auto Size(void) const -> size_t { return bytes_.size(); }

        auto At(const uint8_t* p) const -> bool
        {
            for (size_t i = 0; i < bytes_.size(); ++i)
                if (fixed_[i] && p[i] != bytes_[i])
                    return false;
            return true;
        }

        static constexpr size_t kNone = static_cast<size_t>(-1);
        // Offset of the first match at `from` or later, kNone if there is none.
        auto Next(const uint8_t* data, size_t size, size_t from) const -> size_t
        {
            if (!Valid() || size < bytes_.size())
                return kNone;
            const size_t last = size - bytes_.size(); // the last place a match can start
            while (from <= last)
            {
                const void* hit = std::memchr(data + from + anchor_, bytes_[anchor_], last - from + 1);
                if (hit == nullptr)
                    return kNone;
                from = static_cast<size_t>(static_cast<const uint8_t*>(hit) - data) - anchor_;
                if (At(data + from))
                    return from;
                ++from;
            }
            return kNone;
        }

    private:
        static constexpr auto Digit(char c) -> int
        {
            return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        }
        // Rough order of how often a byte turns up in 32-bit code.
        static constexpr auto Common(uint8_t b) -> int
        {
            constexpr uint8_t kMost[] = {0x00, 0xFF, 0x8B, 0x24, 0x01, 0xE8, 0x89, 0x04, 0x44, 0x08, 0x83, 0x0C, 0x10, 0xC0, 0x02, 0x50, 0x74, 0x85,
                0x4C, 0x8D, 0x51, 0x56, 0x0F, 0x75, 0x5E, 0xC4, 0x14, 0x66, 0xC3, 0x57, 0x52, 0x6A, 0x20, 0x03, 0x18, 0x40, 0x5F, 0x33, 0x90, 0x80};
            for (size_t i = 0; i < sizeof kMost; ++i)
                if (kMost[i] == b)
                    return static_cast<int>(sizeof kMost - i);
            return 0;
        }
        std::vector<uint8_t> bytes_;
        std::vector<bool> fixed_;
        size_t anchor_{0};
    };

    // The answers for one stretch of memory. Code doesn't move while its module is loaded, so each part of it is searched
    // once per pattern. A remembered place is compared again before it's given out: another plugin may have changed it.
    class Finder
    {
        struct Entry
        {
            Pattern pattern;
            std::vector<uintptr_t> found;
            size_t next{0}; // searched up to here
            bool done{false};
        };
        uintptr_t base_{0};
        size_t size_{0};
        std::map<std::string, Entry, std::less<>> entries_;
        int searches_{0};

    public:
        void Range(uintptr_t base, size_t size)
        {
            if (base == base_ && size == size_)
                return;
            entries_.clear();
            base_ = base, size_ = size;
        }

        // The address of match number `nth` (0: the first), 0 if there aren't that many.
        auto Find(std::string_view text, size_t nth = 0) -> uintptr_t
        {
            if (base_ == 0 || size_ == 0)
                return 0;
            auto it = entries_.find(text);
            if (it == entries_.end())
                it = entries_.emplace(std::string(text), Entry{Pattern(text), {}, 0, false}).first;
            Entry& e         = it->second;
            const auto* data = reinterpret_cast<const uint8_t*>(base_);
            if (std::any_of(e.found.begin(), e.found.end(), [&](uintptr_t at) { return !e.pattern.At(reinterpret_cast<const uint8_t*>(at)); }))
                e.found.clear(), e.next = 0, e.done = false;
            while (!e.done && e.found.size() <= nth)
            {
                ++searches_;
                const size_t at = e.pattern.Next(data, size_, e.next);
                e.done          = at == Pattern::kNone;
                if (!e.done)
                    e.found.push_back(base_ + at), e.next = at + 1;
            }
            return nth < e.found.size() ? e.found[nth] : 0;
        }

        // The address of the only match, 0 if there is none or more than one.
        auto FindOnce(std::string_view text) -> uintptr_t
        {
            const uintptr_t at = Find(text);
            return at != 0 && Find(text, 1) == 0 ? at : 0;
        }

        // Look again for patterns that weren't there: another plugin may have put the game's bytes back.
        void ForgetMisses(void)
        {
            for (auto it = entries_.begin(); it != entries_.end();)
                it = it->second.found.empty() ? entries_.erase(it) : std::next(it);
        }

        auto Patterns(void) const -> size_t { return entries_.size(); }
        auto Searches(void) const -> int { return searches_; }
    };
} // namespace farplaneui::patternsearch
