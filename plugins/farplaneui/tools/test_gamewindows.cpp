// Headless test for src/gamewindows.hpp (the walk over the game's open windows).
#include "gamewindows.hpp"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace gw = farplaneui::gamewindows;

namespace
{
    int failures = 0;
    void Check(bool ok, const char* what)
    {
        if (!ok)
        {
            ++failures;
            std::printf("FAIL: %s\n", what);
        }
    }
    // Game memory made of the bytes written so far; anything else can't be read.
    struct Memory
    {
        std::map<uintptr_t, uint8_t> bytes;
        void Put32(uintptr_t at, uintptr_t v)
        {
            for (int i = 0; i < 4; ++i)
                bytes[at + static_cast<uintptr_t>(i)] = static_cast<uint8_t>(v >> (8 * i));
        }
        auto U8(uintptr_t at, uint8_t fallback) const -> uint8_t
        {
            const auto it = bytes.find(at);
            return it != bytes.end() ? it->second : fallback;
        }
        auto U32(uintptr_t at) const -> uintptr_t
        {
            uintptr_t v = 0;
            for (int i = 3; i >= 0; --i)
            {
                const auto it = bytes.find(at + static_cast<uintptr_t>(i));
                if (it == bytes.end())
                    return 0;
                v = (v << 8) | it->second;
            }
            return v;
        }
        // Window number n, linked to the node of window `next` (0: the last)
        void Add(uintptr_t n, uintptr_t next, const char* name)
        {
            const uintptr_t node = n * 0x1000, win = node + 0x100, owner = node + 0x200, header = node + 0x300;
            Put32(node, next * 0x1000), Put32(node + 0x10, win), bytes[node + 0x14] = 0;
            Put32(win + 4, header), Put32(win + 0xC, owner), Put32(owner + 8, win);
            bytes[win + 0x69] = bytes[win + 0x6A] = 1, bytes[win + 0x70] = 0;
            for (uintptr_t i = 0; i < 16; ++i)
                bytes[header + 0x46 + i] = static_cast<uint8_t>(name[i]);
        }
    };
    constexpr uintptr_t kManager = 0x500;
    auto Names(const Memory& m, uintptr_t manager = kManager) -> std::string
    {
        std::string out;
        gw::Walk(m, manager, [&](const auto& w) {
            const auto text  = w.Name();
            const char* name = text.data();
            out += std::string(name + 8, 4) + (w.Closing() ? "-closing" : w.Shown() ? "" : "-hidden") + " ";
        });
        return out;
    }
} // namespace

int main()
{
    Memory m;
    m.Put32(kManager, 0x1000);
    m.Add(1, 2, "menu    aaaa    ");
    m.Add(2, 3, "menu    bbbb    ");
    m.Add(3, 0, "menu    cccc    ");
    Check(Names(m) == "aaaa bbbb cccc ", "every window, in order");
    Check(Names(m, 0).empty(), "no manager: nothing");

    Memory state = m;
    state.bytes[0x1100 + 0x69] = state.bytes[0x1100 + 0x6A] = 0;
    state.bytes[0x2100 + 0x70] = 1;
    Check(Names(state) == "aaaa-hidden bbbb-closing cccc ", "hidden and closing windows are given, and say so");
    state.bytes[0x1100 + 0x6A] = 1;
    Check(Names(state).rfind("aaaa bbbb", 0) == 0, "either of the two bytes shows it");

    Memory bad = m;
    bad.bytes[0x1014] = 1;
    bad.Put32(0x2208, 0x9999);
    Check(Names(bad) == "cccc ", "a node not in use and an owner that points elsewhere are left out");
    bad.Put32(0x3000, 0xDEAD0000);
    Check(Names(bad) == "cccc ", "a next pointer that can't be read ends the list");

    Memory loop = m;
    loop.Put32(0x3000, 0x1000);
    int seen = 0;
    gw::Walk(loop, kManager, [&](const auto&) { ++seen; });
    Check(seen == gw::kMaxNodes, "a list that goes round in circles ends");

    std::printf(failures == 0 ? "All passed\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
