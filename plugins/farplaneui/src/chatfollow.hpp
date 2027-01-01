// Whether the chat log still counts as being at its newest line. A window that changes size, or text that changes
// size, moves the end of the log away from a reader who never scrolled: the scroll position alone would then say
// they had scrolled up, and the log would stop following new lines.
#pragma once

#include <cmath>

namespace farplaneui::chatfollow
{
    class Follower
    {
    public:
        // Call once a frame, before the lines are drawn. scrollMax is the one the window was opened with.
        auto AtBottom(float scrollY, float scrollMax, float viewW, float viewH, float zoom) -> bool
        {
            const bool reshaped = std::fabs(viewW - w_) > 0.01f || std::fabs(viewH - h_) > 0.01f || std::fabs(zoom - zoom_) > 0.0001f;
            w_                  = viewW;
            h_                  = viewH;
            zoom_               = zoom;
            last_               = scrollY >= scrollMax - 4.0f || (reshaped && last_);
            return last_;
        }

    private:
        float w_{0.0f};
        float h_{0.0f};
        float zoom_{1.0f};
        bool last_{false};
    };
} // namespace farplaneui::chatfollow
