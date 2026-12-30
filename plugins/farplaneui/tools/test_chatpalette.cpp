#include "chatpalette.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{
    // The offset of the pattern's only match in the code, or -1.
    int Find(const std::vector<uint8_t>& code, const std::string& pattern)
    {
        int at = -1;
        const std::size_t n = pattern.size() / 2;
        for (std::size_t i = 0; i + n <= code.size(); ++i)
        {
            bool same = true;
            for (std::size_t k = 0; same && k < n; ++k)
            {
                const std::string b = pattern.substr(k * 2, 2);
                same = b == "??" || std::strtoul(b.c_str(), nullptr, 16) == code[i + k];
            }
            if (same && at >= 0)
                return -1;
            if (same)
                at = static_cast<int>(i);
        }
        return at;
    }
    uint32_t Dword(const std::vector<uint8_t>& code, std::size_t at)
    {
        uint32_t v = 0;
        std::memcpy(&v, code.data() + at, 4);
        return v;
    }
    int Fail(const char* what)
    {
        std::fprintf(stderr, "Chat palette: %s\n", what);
        return EXIT_FAILURE;
    }
} // namespace

int main()
{
    using namespace farplaneui::chatpalette;
    // The client's lookup with its table at 0x10445566.
    std::vector<uint8_t> code = {0x90, 0x90, 0xA0, 0x66, 0x55, 0x44, 0x10, 0x33, 0xC9, 0x84, 0xC0, 0x74, 0x1A, 0x0F, 0xBF, 0x54, 0x24, 0x04, 0x25, 0xFF,
        0x00, 0x00, 0x00, 0x3B, 0xC2, 0x74, 0x12, 0x8A, 0x04, 0xCD, 0x6E, 0x55, 0x44, 0x10, 0x41, 0x84, 0xC0, 0x75, 0xEB, 0xB8, 0x80, 0x80, 0x80, 0x80,
        0xC3, 0x8B, 0x04, 0xCD, 0x6A, 0x55, 0x44, 0x10, 0xC3};
    const int whole = Find(code, kColorLookup);
    if (whole != 2 || Dword(code, whole + 1) != 0x10445566u)
        return Fail("the untouched lookup's table was not found");
    // A hook over its first 9 bytes, as Tsunagi puts there: a jump and four nops.
    const uint8_t hook[9] = {0xE9, 0x11, 0x22, 0x33, 0x44, 0x90, 0x90, 0x90, 0x90};
    std::memcpy(code.data() + 2, hook, sizeof hook);
    if (Find(code, kColorLookup) != -1)
        return Fail("a hooked lookup matched the whole pattern");
    const int loop = Find(code, kColorLoop);
    if (loop < 0 || Dword(code, loop + kLoopOperand) - kEntryBytes != 0x10445566u)
        return Fail("a hooked lookup's table was not found");
    std::puts("Chat palette tests passed");
}
