// Tests for src/pearlart.hpp: the pearl shows its linkshell's colour, whatever the colour, in a setting that doesn't change.
#include "pearlart.hpp"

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
    namespace pa = farplaneui::pearlart;
    constexpr int kSize = 40;

    for (const uint32_t rgb : {0x2FCFDFu, 0xFF0000u, 0x00FF00u, 0x0000FFu, 0xFFFFFFu, 0x000000u, 0x7F7F7Fu})
    {
        const std::string name = std::to_string(rgb);
        bool fits = true;
        for (int y = 0; y < kSize; ++y)
            for (int x = 0; x < kSize; ++x)
            {
                const auto c = pa::Pixel(x, y, kSize, rgb);
                for (const float v : {c.r, c.g, c.b, c.a})
                    fits &= v >= 0.0f && v <= 1.0001f; // false for a NaN
            }
        check(fits, "every pixel is a colour: " + name);
        check(pa::At(-0.99f, -0.99f, rgb).a == 0.0f && pa::At(0.99f, 0.99f, rgb).a == 0.0f, "clear corners: " + name);
        const auto lamp = pa::At(-0.225f, -0.27f, rgb);
        check(lamp.r > 0.9f && lamp.g > 0.9f && lamp.b > 0.9f, "a white light on it: " + name);
        const auto ring = pa::At(-0.52f, -0.65f, rgb);
        check(ring.a > 0.9f && ring.r > ring.g && ring.g > ring.b && ring.r > 0.8f, "a gold setting: " + name);
    }
    // The ball's middle: the linkshell's colour, not the ring's or the light's.
    const auto teal = pa::At(0.05f, 0.05f, 0x2FCFDF), red = pa::At(0.05f, 0.05f, 0xE02020);
    check(teal.b > teal.r + 0.3f && teal.g > teal.r + 0.3f, "teal is teal");
    check(red.r > red.b + 0.4f && red.r > red.g + 0.4f, "red is red");
    const auto top = pa::At(-0.45f, 0.0f, 0x7F7F7F), bottom = pa::At(0.68f, 0.1f, 0x7F7F7F);
    check(top.g > bottom.g + 0.1f, "lit from the left");

    if (failures == 0)
        std::printf("pearlart: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
