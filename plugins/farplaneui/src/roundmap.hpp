#pragma once

/** The Metalworks and Farplane dock themes' round map window: a square plate with a round hole, drawn over the square map. */
namespace farplaneui::roundmap
{
    // The hole's radius, as a part of the plate's side. The themes' art generators read it from here to cut the hole.
    inline constexpr float kHole = 0.46f;

    // Whether a dot `radius` big, `dx`, `dy` from the map's centre, is wholly inside the hole.
    constexpr auto DotShows(float side, float dx, float dy, float radius) -> bool
    {
        const float room = side * kHole - radius;
        return room >= 0.0f && dx * dx + dy * dy <= room * room;
    }
} // namespace farplaneui::roundmap
