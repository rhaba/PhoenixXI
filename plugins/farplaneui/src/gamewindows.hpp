#pragma once
// The game's list of open windows, walked in one place. `Reader` reads game memory: read.U8(address, fallback) and
// read.U32(address), which gives 0 for an address it can't read.
//   node: +0 next, +0x10 window, +0x14 nonzero: not in use
//   window: +4 header, +0xC owner (its +8 points back at the window), +0x69/+0x6A frame and content shown, +0x70 closing
//   header: +0x46 the name, "menu    inventor"
// Headless: tools/test_gamewindows.cpp includes this without Ashita.

#include <array>
#include <cstdint>

namespace farplaneui::gamewindows
{
    constexpr int kMaxNodes = 512; // a damaged list must not hang the game

    template <typename Reader>
    struct Window
    {
        const Reader& read;
        uintptr_t at{0}, owner{0}, header{0};

        auto Closing(void) const -> bool { return read.U8(at + 0x70, 1) != 0; }
        auto Shown(void) const -> bool { return read.U8(at + 0x69, 0) != 0 || read.U8(at + 0x6A, 0) != 0; }
        auto Name(void) const -> std::array<char, 17> // zero-terminated
        {
            std::array<char, 17> out{};
            for (uintptr_t i = 0; i < 16; ++i)
                out[i] = static_cast<char>(read.U8(header + 0x46 + i, 0));
            return out;
        }
    };

    template <typename Reader, typename Fn>
    void Walk(const Reader& read, uintptr_t manager, Fn&& each)
    {
        if (manager == 0)
            return;
        uintptr_t node = read.U32(manager);
        for (int n = 0; node != 0 && n < kMaxNodes; ++n, node = read.U32(node))
        {
            if (read.U8(node + 0x14, 1) != 0)
                continue;
            Window<Reader> w{read, read.U32(node + 0x10)};
            if (w.at == 0)
                continue;
            w.header = read.U32(w.at + 4);
            w.owner  = read.U32(w.at + 0xC);
            if (w.header != 0 && w.owner != 0 && read.U32(w.owner + 8) == w.at)
                each(w);
        }
    }
} // namespace farplaneui::gamewindows
