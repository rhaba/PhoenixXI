// Tests for src/tileband.hpp: the tiles cover the band without gaps, and both ends are cut alike.
#include "tileband.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{
    int failures = 0;
    void Check(bool ok, const char* what, float x0, float x1, float tile)
    {
        if (ok)
            return;
        std::fprintf(stderr, "FAIL: %s (%.0f to %.0f, tile %.0f)\n", what, x0, x1, tile);
        ++failures;
    }
    auto Pieces(float x0, float x1, float tile) -> std::vector<farplaneui::tileband::Piece>
    {
        std::vector<farplaneui::tileband::Piece> out;
        farplaneui::tileband::Cover(x0, x1, tile, [&](const auto& p) { out.push_back(p); });
        return out;
    }
} // namespace

int main()
{
    const struct { float x0, x1, tile; } bands[] = {
        {13, 1403, 36}, {1409, 1907, 36}, {0, 72, 36}, {0, 73, 36}, {17, 2000, 48}, {-40, 300, 36}, // a pop-out sliding in from the left
        {5, 25, 36}, {5, 6, 36}, // narrower than a tile
    };
    for (const auto& b : bands)
    {
        const auto pieces = Pieces(b.x0, b.x1, b.tile);
        Check(!pieces.empty(), "a band has tiles", b.x0, b.x1, b.tile);
        if (pieces.empty())
            continue;
        float at = b.x0;
        for (const auto& p : pieces)
        {
            Check(p.x == at && p.w > 0, "each piece starts where the last one ended", b.x0, b.x1, b.tile);
            Check(p.u0 >= 0 && p.u1 <= 1 && std::fabs((p.u1 - p.u0) * b.tile - p.w) < 0.01f, "a tile is cut, never squeezed", b.x0, b.x1, b.tile);
            at = p.x + p.w;
        }
        Check(at == b.x1, "the tiles reach the end", b.x0, b.x1, b.tile);
        // Mirrored about the star: what the left end shows, the right end shows reversed, to within a pixel.
        const float sum = pieces.front().u0 + pieces.back().u1 - 2 * farplaneui::tileband::kMirror;
        Check(std::fabs(sum - std::round(sum)) * b.tile <= 2.01f, "both ends are cut alike", b.x0, b.x1, b.tile);
    }
    Check(Pieces(10, 10, 36).empty() && Pieces(10, 5, 36).empty() && Pieces(0, 100, 0).empty(), "nothing to cover, nothing drawn", 0, 0, 0);
    if (failures != 0)
        return EXIT_FAILURE;
    std::puts("Tile band tests passed");
}
