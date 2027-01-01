// Tests for src/readable.hpp: colours made for dark panels read on paper once darkened, and no darker than they need.
#include "readable.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace
{
    struct Colour
    {
        float r, g, b, a;
    };
    int failures = 0;
    void Check(bool ok, const char* what, const Colour& c)
    {
        if (ok)
            return;
        std::fprintf(stderr, "FAIL: %s (%.2f %.2f %.2f)\n", what, static_cast<double>(c.r), static_cast<double>(c.g), static_cast<double>(c.b));
        ++failures;
    }
} // namespace

int main()
{
    using namespace farplaneui::readable;
    Check(std::fabs(Contrast(Luminance(1, 1, 1), Luminance(0, 0, 0)) - 21.0f) < 0.1f, "black on white is 21 to 1", {1, 1, 1, 1});
    Check(Contrast(0.2f, 0.7f) == Contrast(0.7f, 0.2f), "contrast is the same either way round", {});

    const float paper = Luminance(0xF1 / 255.0f, 0xDD / 255.0f, 0xC3 / 255.0f);
    for (const Colour c : {Colour{1, 1, 1, 1}, Colour{1, 1, 0.4f, 0.5f}, Colour{0.6f, 0.75f, 0.9f, 1}, Colour{0.3f, 1, 0.3f, 1}, Colour{1, 0.5f, 0.5f, 1}, Colour{0.95f, 0.75f, 0.4f, 1}})
    {
        const Colour d       = Darken(c, paper);
        const float contrast = Contrast(Luminance(d.r, d.g, d.b), paper);
        Check(contrast >= kContrast && contrast < kContrast + 0.3f, "it reads, and is darkened no more than it needs", c);
        Check(d.a == c.a, "its alpha is kept", c);
        Check(std::fabs(d.r * c.g - d.g * c.r) < 0.001f && std::fabs(d.g * c.b - d.b * c.g) < 0.001f, "its hue is kept", c);
    }
    const Colour ink{0.11f, 0.09f, 0.08f, 1};
    const Colour same = Darken(ink, paper);
    Check(same.r == ink.r && same.g == ink.g && same.b == ink.b, "a colour that reads is left alone", ink);

    if (failures != 0)
        return EXIT_FAILURE;
    std::puts("Readable colour tests passed");
}
