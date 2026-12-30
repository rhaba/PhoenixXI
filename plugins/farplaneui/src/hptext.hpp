#pragma once

#include <cstdint>

namespace farplaneui::hptext
{
    // Where the HP text changes colour. The Metalworks dock theme marks the same points on the party's HP bars.
    inline constexpr float kSteps[] = {0.25f, 0.50f, 0.75f};

    // Discrete native-style HP warnings, independent of decorative bar gradients.
    // Input is the same 0..1 HP fraction used to draw the member's bar.
    constexpr auto Color(float fraction) -> uint32_t
    {
        if (fraction <= kSteps[0]) return 0xff4040;
        if (fraction <= kSteps[1]) return 0xffa040;
        if (fraction <= kSteps[2]) return 0xffff40;
        return 0xffffff;
    }

    // The x of step `step`'s mark on a bar at `x`, `width` wide, where the bar's fill ends at that HP: ImGui fills
    // inside the bar's border.
    constexpr auto MarkX(float x, float width, float border, float step) -> float
    {
        return x + border + (width - 2.0f * border) * step;
    }
    // Whether the marks stand clear of the text at the bar's ends, each `textWidth` in from its end.
    constexpr auto MarksFit(float width, float leftText, float rightText) -> bool
    {
        return leftText < width * kSteps[0] && rightText < width * (1.0f - kSteps[2]);
    }
}
