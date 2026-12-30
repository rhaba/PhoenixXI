#pragma once

#include <cmath>

/** The band of tiles a dock theme lays along the top of its panels (Whitegate's stars, Winter's icicles): where each tile
 * goes. The tile is the theme's band_tile.png. */
namespace farplaneui::tileband
{
    // The tile is mirrored about this point, as a part of its width: the middle of the star
    // (tools/gen_whitegate_dock.py draws it there).
    inline constexpr float kMirror = 0.25f;

    // One tile, or the part of one that fits: where it goes, and which part of the texture it shows.
    struct Piece
    {
        float x, w, u0, u1;
    };

    // Covers x0..x1 with tiles `tile` wide, calling emit(Piece) for each from left to right. A star stands in the middle,
    // so both ends are cut alike. With whole numbers in, the pieces meet on whole pixels and show no seams.
    template <class Emit>
    void Cover(float x0, float x1, float tile, Emit&& emit)
    {
        if (tile < 1.0f || x1 <= x0)
            return;
        const float middle = std::floor((x0 + x1) * 0.5f - tile * kMirror);
        const float first  = middle - std::ceil((middle - x0) / tile) * tile;
        for (int i = 0;; ++i)
        {
            const float at = first + static_cast<float>(i) * tile;
            if (at >= x1)
                return;
            const float left = at < x0 ? x0 : at, right = at + tile > x1 ? x1 : at + tile;
            if (right > left)
                emit(Piece{left, right - left, (left - at) / tile, (right - at) / tile});
        }
    }
} // namespace farplaneui::tileband
