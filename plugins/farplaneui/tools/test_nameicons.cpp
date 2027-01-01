// Tests for src/nameicons.hpp: a name's letters and icons come apart, and every icon the game has gets one of ours.
#include "nameicons.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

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
    namespace ni = farplaneui::nameicons;

    const auto plain = ni::Split("Claude");
    check(std::string(plain.text) == "Claude" && plain.count == 0, "a plain name stays as it is");
    const auto pearl = ni::Split("\x90\x92 Claude");
    check(std::string(pearl.text) == "Claude" && pearl.count == 2, "icons in front come off, and the blank after them");
    check(pearl.count == 2 && pearl.icons[0]->code == 0x90 && pearl.icons[1]->code == 0x92, "icons keep the game's order");
    check(pearl.icons[1]->rgb == 0, "the pearl takes the linkshell's colour");
    const auto behind = ni::Split("Old Man \x9C");
    check(std::string(behind.text) == "Old Man" && behind.count == 1, "an icon behind the name, a blank inside it");
    check(ni::Split("     ").text[0] == '\0', "a blank name is no name");
    check(ni::Split("\x92 ").text[0] == '\0', "an icon alone is no name");
    check(std::string(ni::Split("A\x01\x1F\x7E").text) == "A\x7E", "control bytes are dropped");
    const auto many = ni::Split("\x8E\x8F\x90\x91\x92\x93\x94\x9C X");
    check(many.count == many.icons.size() && std::string(many.text) == "X", "more icons than fit: the first ones, and the name");
    const auto endless = ni::Split("0123456789012345678901234567890123456789");
    check(std::string(endless.text).size() == 36, "no more than the game reads");

    // A teal linkshell, as the game keeps it: red 0x2F, green 0xCF, blue 0xDF, and no opacity.
    check(ni::ShellRgb(0x00DFCF2F) == 0x2FCFDF, "the linkshell's colour, red and blue the right way round");
    check(ni::ShellRgb(0xFF0000FF) == 0xFF0000, "without what is above the colour");

    for (int c = 0x8E; c <= 0xB1; ++c)
        check(ni::Of(static_cast<uint8_t>(c)) != nullptr, "every icon of the game's shows something: " + std::to_string(c));
    for (const int c : {0x41, 0x80, 0x8D, 0xB2, 0xD0, 0xFF})
        check(ni::Of(static_cast<uint8_t>(c)) == nullptr, "not an icon: " + std::to_string(c));
    for (const ni::Icon& i : ni::kIcons)
    {
        check(ni::Of(i.code) == &i, "one line per icon: " + std::to_string(i.code));
        check(i.sheet >= 0 && i.sheet < 32, "a place in the game's picture: " + std::to_string(i.code));
    }
    check(ni::Of(ni::kPearl)->shape == ni::Shape::Pearl, "the pearl is one");

    // Each shape fills a fair part of its box, never the corners, and no two are alike.
    constexpr int kGrid = 32;
    std::string seen[ni::kShapes];
    for (size_t s = 0; s < ni::kShapes; ++s)
    {
        int filled = 0;
        for (int y = 0; y < kGrid; ++y)
            for (int x = 0; x < kGrid; ++x)
            {
                const bool in = ni::Covers(static_cast<ni::Shape>(s), (static_cast<float>(x) + 0.5f) / kGrid * 2 - 1, (static_cast<float>(y) + 0.5f) / kGrid * 2 - 1);
                seen[s] += in ? '#' : '.';
                filled += in ? 1 : 0;
            }
        check(filled > kGrid * kGrid / 5 && filled < kGrid * kGrid * 4 / 5, "shape " + std::to_string(s) + " covers " + std::to_string(filled));
        check(seen[s].front() == '.' && seen[s].back() == '.', "shape " + std::to_string(s) + " leaves its corners free");
        for (size_t o = 0; o < s; ++o)
            check(seen[o] != seen[s], "shapes " + std::to_string(o) + " and " + std::to_string(s) + " look the same");
    }

    if (failures == 0)
        std::printf("nameicons: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
