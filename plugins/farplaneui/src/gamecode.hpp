#pragma once
// Where things are in the game's code and data: the only place that searches FFXiMain. A panel asks here and never
// searches itself (tools/test_sharedlookups.cpp fails if one does). Game thread only.

#include "gamewindows.hpp"
#include "host/host.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace farplaneui::gamecode
{
    struct Image
    {
        uintptr_t base{0}, size{0};
        explicit operator bool(void) const { return base != 0; }
        auto Holds(uintptr_t at) const -> bool { return at >= base && at < base + size; }
    };
    // FFXiMain in memory; false while it isn't loaded.
    auto Game(void) -> Image;

    // Address of match number `nth` of a pattern (patternsearch.hpp) in FFXiMain, 0 if it isn't there. Remembered.
    auto Find(std::string_view pattern, size_t nth = 0) -> uintptr_t;
    // The same for a pattern that must be there exactly once: 0 otherwise. What code that patches or calls the game uses.
    auto FindOnce(std::string_view pattern) -> uintptr_t;
    // Before trying again after a failure the player can fix (another plugin's change to the game's code).
    void ForgetMisses(void);

    // The manager of the game's windows (its first field is the window list; int16 width and height at +0x80 / +0x82), or 0.
    auto WindowManager(void) -> uintptr_t;

    struct MemoryReader
    {
        auto U8(uintptr_t at, uint8_t fallback) const -> uint8_t { return host::SafeRead<uint8_t>(at, fallback); }
        auto U32(uintptr_t at) const -> uintptr_t { return host::SafeRead<uint32_t>(at, 0u); }
    };
    using Window = gamewindows::Window<MemoryReader>;
    // Every window the game has open now, hidden and closing ones too.
    template <typename Fn>
    void ForEachWindow(Fn&& each)
    {
        gamewindows::Walk(MemoryReader{}, WindowManager(), each);
    }

    // One line for /fpui status: how many places were looked up, in how many searches, and the time they took.
    auto Report(void) -> std::string;
} // namespace farplaneui::gamecode
