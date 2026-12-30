// Tests for src/menustrip.hpp: which of a strip's three texts is the one on the screen.
#include "menustrip.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
    constexpr uintptr_t kOwner = 0x1000;
    struct Memory
    {
        std::vector<uint8_t> bytes = std::vector<uint8_t>(0x400, 0);
        auto U8(uintptr_t at, uint8_t fallback) const -> uint8_t { return at >= kOwner && at - kOwner < bytes.size() ? bytes[at - kOwner] : fallback; }
        void Put(uintptr_t at, const std::string& s)
        {
            for (size_t i = 0; i < s.size(); ++i)
                bytes[at + i] = static_cast<uint8_t>(s[i]);
        }
    };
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
    namespace ms = farplaneui::menustrip;

    Memory m;
    check(ms::Shown(m, kOwner, ms::kTitleTexts).empty(), "no menu open: nothing");
    check(ms::Shown(m, 0, ms::kTitleTexts).empty(), "no window: nothing");
    m.Put(0x118, "Main Menu");
    check(ms::Shown(m, kOwner, ms::kTitleTexts) == "Main Menu", "the first text");
    check(ms::Shown(m, kOwner, ms::kHelpTexts).empty(), "the help isn't the title");
    m.Put(0x2AE, "Synthesis");
    check(ms::Shown(m, kOwner, ms::kTitleTexts) == "Synthesis", "a menu over another: its own title");
    m.bytes[0x2AE] = 0;
    m.Put(0x1E3, "Items");
    check(ms::Shown(m, kOwner, ms::kTitleTexts) == "Items", "the last text that isn't empty");
    m.Put(0x94, std::string(400, 'x'));
    m.bytes[0x15F] = m.bytes[0x22A] = 0;
    check(ms::Shown(m, kOwner, ms::kHelpTexts).size() == ms::kTextBytes, "never past a text's own bytes");
    check(ms::Shown(m, kOwner + 0x10000, ms::kHelpTexts).empty(), "memory that can't be read: nothing");

    struct Box
    {
        float x0, y0, x1, y1;
    };
    const auto beside = [](const std::vector<Box>& boxes) { return ms::Beside(boxes, 16, 48, 500, 34, 12, 1920); };
    check(beside({}) == 16, "no windows: its own place");
    check(beside({{16, 100, 380, 400}, {1800, 48, 1910, 200}}) == 16, "windows elsewhere");
    check(beside({{16, 48, 381, 103}, {16, 104, 381, 300}}) == 393, "beside the one it would cover");
    check(beside({{400, 40, 700, 90}, {16, 48, 381, 103}}) == 712, "and beside the next one, in any order");
    check(beside({{16, 48, 1500, 103}}) == 16, "no room: its own place");

    if (failures == 0)
        std::printf("menustrip: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
