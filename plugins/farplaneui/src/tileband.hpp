#pragma once

#include <cmath>

/** The band of tiles a dock theme lays along the top of its panels (Whitegate's stars, Winter's icicles), and the painting
 * that rises out of the dock's top in Flower field and Moonlit lake: where each tile, or copy of the painting, goes. */
namespace farplaneui::tileband
{
    // The tile is mirrored about this point, as a part of its width: the middle of the star
    // (tools/gen_whitegate_dock.py draws it there).
    inline constexpr float kMirror = 0.25f;

    // The painting (dock_painting.png), px at 1080p: how far it stands above the dock and reaches into it, and how many
    // times as wide as tall it is. kPartyAspect is the same for the party's picture (party_art.png), of which a narrower
    // panel shows the middle. tools/farplane_art.py reads them from here.
    inline constexpr float kPaintingAbove = 132.0f, kPaintingInside = 30.0f, kPaintingAspect = 11.8f;
    inline constexpr float kPartyAspect = 6.0f;

    // One tile, or the part of one that fits: where it goes, and which part of the texture it shows.
    struct Piece
    {
        float x, w, u0, u1;
    };

    // Covers x0..x1 with tiles `tile` wide, one of them starting at `origin`, wherever that is: a picture that lies still on
    // the screen while panels show parts of it.
    template <class Emit>
    void Run(float x0, float x1, float origin, float tile, Emit&& emit)
    {
        if (tile < 1.0f || x1 <= x0)
            return;
        const float first = origin + std::floor((x0 - origin) / tile) * tile;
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

    // Covers x0..x1 with tiles `tile` wide, calling emit(Piece) for each from left to right. A star stands in the middle,
    // so both ends are cut alike. With whole numbers in, the pieces meet on whole pixels and show no seams.
    template <class Emit>
    void Cover(float x0, float x1, float tile, Emit&& emit)
    {
        if (tile < 1.0f || x1 <= x0)
            return;
        Run(x0, x1, std::floor((x0 + x1) * 0.5f - tile * kMirror), tile, emit);
    }

    // Covers x0..x1 with a picture `w` wide in the middle, and its mirror image and itself by turns past its ends, so it
    // meets itself without a seam. A mirrored piece has u0 > u1.
    template <class Emit>
    void Mirrored(float x0, float x1, float w, Emit&& emit)
    {
        const float origin = std::floor((x0 + x1 - w) * 0.5f);
        Run(x0, x1, origin, w, [&](const Piece& p) {
            const auto copy = static_cast<int>(std::floor((p.x + p.w * 0.5f - origin) / w));
            emit(copy % 2 == 0 ? p : Piece{p.x, p.w, 1.0f - p.u0, 1.0f - p.u1});
        });
    }
} // namespace farplaneui::tileband
