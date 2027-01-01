// Tests for src/gameicons.hpp: an icon out of a picture in a DAT. With a DAT's path as its argument it reads that one and
// writes each icon, cut out, to stdout as hex, to look at.
#include "gameicons.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
    namespace gi = farplaneui::gameicons;

    int failures = 0;
    void Check(bool ok, const std::string& what)
    {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    }
    void Put32(std::vector<uint8_t>& out, uint32_t v)
    {
        for (int i = 0; i < 4; ++i)
            out.push_back(static_cast<uint8_t>(v >> (8 * i)));
    }
    // A picture 128 x 64 whose icon n is all of one colour: red n, in fifths of 31 bits, and whole but for its first pixel.
    auto Picture(bool dxt3) -> std::vector<uint8_t>
    {
        std::vector<uint8_t> out{0xA1};
        for (const char c : gi::kNameIcons)
            out.push_back(static_cast<uint8_t>(c));
        Put32(out, 40), Put32(out, 128), Put32(out, 64);
        out.resize(out.size() + 28);
        for (const char c : {dxt3 ? '3' : '1', 'T', 'X', 'D'})
            out.push_back(static_cast<uint8_t>(c));
        out.resize(out.size() + 8);
        for (uint32_t by = 0; by < 16; ++by)
            for (uint32_t bx = 0; bx < 32; ++bx)
            {
                const uint32_t n = by / 4 * 8 + bx / 4;
                const bool first = by % 4 == 0 && bx % 4 == 0;
                if (dxt3)
                    Put32(out, first ? 0x88888880u : 0x88888888u), Put32(out, 0x88888888u);
                // DXT1: the second end is the larger, so pick 3 is clear.
                Put32(out, dxt3 ? (n << 11) : (n << 11) | 0xFFFF0000u);
                Put32(out, !dxt3 && first ? 3u : 0u);
            }
        return out;
    }
} // namespace

int main(int argc, char** argv)
{
    if (argc > 1)
    {
        std::ifstream in(argv[1], std::ios::binary);
        const std::vector<uint8_t> dat{std::istreambuf_iterator<char>(in), {}};
        for (int n = 0; n < gi::kIcons; ++n)
        {
            const auto icon = gi::Find(dat, gi::kNameIcons, n);
            if (!icon)
            {
                std::fprintf(stderr, "no name icons in %s\n", argv[1]);
                return EXIT_FAILURE;
            }
            const auto cut = gi::Trim(*icon);
            std::printf("%d ", cut.size);
            for (const uint8_t v : cut.rgba)
                std::printf("%02x", v);
            std::printf("\n");
        }
        return EXIT_SUCCESS;
    }

    for (const bool dxt3 : {true, false})
    {
        const std::string kind = dxt3 ? " (DXT3)" : " (DXT1)";
        const auto picture     = Picture(dxt3);
        for (const int n : {0, 7, 8, 31})
        {
            const auto icon = gi::Find(picture, gi::kNameIcons, n);
            Check(icon && icon->size == 16, "an icon is there" + kind);
            if (!icon)
                continue;
            bool same = true;
            for (size_t i = 4; i < icon->rgba.size(); i += 4)
                same &= icon->rgba[i] == n * 255 / 31 && icon->rgba[i + 3] == 255;
            Check(same, "and is that one, whole" + kind);
            Check(icon->rgba[3] == 0, "its first pixel is clear" + kind);
        }
        // The name alone, before the picture.
        std::vector<uint8_t> after(gi::kNameIcons.begin(), gi::kNameIcons.end());
        after.resize(after.size() + 60);
        after.insert(after.end(), picture.begin(), picture.end());
        Check(gi::Find(after, gi::kNameIcons, 8).has_value(), "the name without a picture is passed over" + kind);

        for (const size_t cut : {size_t{0}, size_t{10}, size_t{17}, size_t{40}, size_t{68}, picture.size() - 1})
            Check(!gi::Find(std::span(picture).first(cut), gi::kNameIcons, 8), "a file cut short has none" + kind);
        auto other = picture;
        other[57]  = '5';
        Check(!gi::Find(other, gi::kNameIcons, 8), "nor has a kind we don't read" + kind);
        other = picture, other[21] = 130;
        Check(!gi::Find(other, gi::kNameIcons, 8), "nor one of another size" + kind);
        Check(!gi::Find(picture, gi::kNameIcons, -1) && !gi::Find(picture, gi::kNameIcons, 32), "nor is there a 33rd icon" + kind);
    }

    gi::Icon icon{8, std::vector<uint8_t>(8 * 8 * 4)};
    for (const int at : {2 * 8 + 3, 5 * 8 + 4}) // 2 wide, 4 tall
        icon.rgba[static_cast<size_t>(at) * 4 + 3] = 255;
    const auto cut = gi::Trim(icon);
    Check(cut.size == 6 && cut.rgba[(1 * 6 + 2) * 4 + 3] == 255 && cut.rgba[(4 * 6 + 3) * 4 + 3] == 255, "cut to what is drawn, in the middle, with a border");
    Check(gi::Trim(gi::Icon{8, std::vector<uint8_t>(8 * 8 * 4)}).size == 0, "nothing drawn, no icon");

    Check(gi::Tint(128, 0xFF8000, 0) == 1.0f && gi::Tint(255, 0xFF8000, 2) == 0.0f, "a mid grey is the colour itself");
    Check(gi::Bright(0) == 0.0f && gi::Bright(100) > 100 / 255.0f && gi::Bright(255) == 1.0f, "brighter, and never past white");
    Check(gi::Tint(64, 0x808080, 1) < gi::Tint(128, 0x808080, 1), "a dark one darker");

    if (failures == 0)
        std::printf("gameicons: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
