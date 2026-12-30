// Tests for src/roundmap.hpp: which minimap dots show in the round map window.
#include "roundmap.hpp"
#include <cstdio>
#include <cstdlib>

int main()
{
    using farplaneui::roundmap::DotShows;
    // A 200 px plate has a hole of radius 92; a dot of radius 4 shows up to 88 from the centre.
    const struct { float side, dx, dy, radius; bool expected; } cases[] = {
        {200, 0, 0, 4, true}, {200, 87.9f, 0, 4, true}, {200, 0, -87.9f, 4, true}, {200, 88.1f, 0, 4, false}, {200, 0, 88.1f, 4, false},
        {200, 62, 62, 4, true}, {200, -63, 63, 4, false}, // on the diagonal
        {200, 80, 80, 4, false},                          // on the square map, but under the plate
        {400, 80, 80, 4, true},                           // the hole grows with the plate
        {16, 0, 0, 8, false},                             // a dot bigger than the hole
    };
    for (const auto& c : cases)
        if (DotShows(c.side, c.dx, c.dy, c.radius) != c.expected)
        {
            std::fprintf(stderr, "Wrong at side %.0f, dot %.1f, %.1f: expected %d\n", c.side, c.dx, c.dy, c.expected);
            return EXIT_FAILURE;
        }
    std::puts("Round map tests passed");
}
