// Tests for src/netreadout.hpp: the game's traffic numbers, found through its own code.
#include "netreadout.hpp"
#include "patternsearch.hpp"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

namespace nr = farplaneui::netreadout;

namespace
{
    constexpr uintptr_t kCode = 0x1000, kPointer = 0x52A0F48, kNetwork = 0x700000;
    struct Memory
    {
        std::map<uintptr_t, uint32_t> words;
        auto U32(uintptr_t at) const -> uintptr_t
        {
            const auto it = words.find(at);
            return it != words.end() ? it->second : 0;
        }
    };
    // `place`: where the numbers are in the network object; it moved between client versions.
    auto Game(uint32_t place, int32_t received, int32_t sent, int32_t quality) -> Memory
    {
        Memory m;
        m.words[kCode + nr::kNetworkAt] = static_cast<uint32_t>(kPointer);
        m.words[kCode + nr::kPlaceAt]   = place;
        m.words[kPointer]               = static_cast<uint32_t>(kNetwork);
        m.words[kNetwork + place]       = static_cast<uint32_t>(received);
        m.words[kNetwork + place + 4]   = static_cast<uint32_t>(sent);
        m.words[kNetwork + place + 8]   = static_cast<uint32_t>(quality);
        return m;
    }
} // namespace

int main()
{
    int failures = 0;
    const auto check = [&failures](bool ok, const std::string& what) {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    };

    for (const uint32_t place : {0x4630u, 0x4638u})
    {
        const auto t = nr::Read(Game(place, 342, 128, 98), kCode);
        check(t && t->received == 342 && t->sent == 128 && t->quality == 98, "received, sent and quality, in that order");
    }
    check(nr::Read(Game(0x4638, 0, 0, 0), kCode).has_value(), "a silent server is a reading too");
    check(!nr::Read(Game(0x4638, 342, 128, 98), 0), "the code wasn't found: nothing");
    check(!nr::Read(Memory{}, kCode), "memory that can't be read: nothing");
    auto early              = Game(0x4638, 342, 128, 98);
    early.words[kPointer] = 0;
    check(!nr::Read(early, kCode), "no network object yet: nothing");
    check(!nr::Read(Game(0x4638, -5, 128, 98), kCode) && !nr::Read(Game(0x4638, 342, 2'000'000'000, 98), kCode) && !nr::Read(Game(0x4638, 342, 128, 101), kCode),
        "numbers that can't be these: nothing");

    // The code as the Ashita client has it (2026-12-29).
    const uint8_t code[] = {0x83, 0xEC, 0x10, 0xA1, 0xA4, 0x1C, 0x2A, 0x05, 0x56, 0x85, 0xC0, 0x57, 0x89, 0x4C, 0x24, 0x08, 0x0F, 0x84, 0x60, 0x01, 0x00, 0x00,
        0xA1, 0x48, 0x0F, 0x2A, 0x05, 0x53, 0x05, 0x38, 0x46, 0x00, 0x00, 0x55, 0x50, 0xE8, 0x08, 0xA3, 0xEF, 0xFF};
    farplaneui::patternsearch::Finder finder;
    finder.Range(reinterpret_cast<uintptr_t>(code), sizeof code);
    check(finder.FindOnce(nr::kDraw) == reinterpret_cast<uintptr_t>(code), "the pattern finds the game's code");
    check(code[nr::kNetworkAt] == 0x48 && code[nr::kPlaceAt] == 0x38 && code[nr::kPlaceAt + 1] == 0x46, "and the two places in it");

    check(nr::LevelOf(0) == nr::Level::None && nr::LevelOf(29) == nr::Level::Poor && nr::LevelOf(30) == nr::Level::Fair && nr::LevelOf(59) == nr::Level::Fair &&
            nr::LevelOf(60) == nr::Level::Good && nr::LevelOf(100) == nr::Level::Good,
        "the colours change where the game's arrows do");

    const auto shows = [&](int32_t bytes, const char* want) { check(nr::Short(bytes) == want, "expected " + std::string(want) + ", got " + nr::Short(bytes)); };
    shows(0, "0"), shows(999, "999"), shows(1000, "1.0k"), shows(1234, "1.2k"), shows(9'949, "9.9k"), shows(9'950, "10k"), shows(34'400, "34k"), shows(999'499, "999k"), shows(999'500, "1.0M");

    if (failures == 0)
        std::printf("netreadout: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
