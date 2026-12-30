// FarplaneUI - whether the game's own target box is on the screen, and how it's put away (pure, tested headless by
// tools/test_targetbox.cpp).
//
// The game draws the cursor over your target, and the sub-target's, as part of this window's draw. So the box is never
// switched off as the other game windows are: that takes the cursor with it. It's moved off the screen instead, where the game goes
// on drawing it, and the cursor with it at its own place over the target (mod_cmdmenu.cpp, KeepTargetBox).
#pragma once

#include <cstdint>
#include <cstring>

namespace farplaneui
{
    struct TargetBox
    {
        bool hide{true};      // "Hide target box"
        bool barOn{false};    // FarplaneUI's target bar is on: it names whatever is targeted, doors and counters too
        bool object{false};   // a door, counter, home point... is targeted
        bool noTarget{false}; // nothing is
        bool event{false};    // talking to somebody, or a cutscene

        // With the bar on, never, not even with no target: a target would show in the box for a frame. With the bar off, the
        // box still names what the target ring leaves out.
        [[nodiscard]] constexpr auto Shown() const -> bool { return !hide || (!barOn && (object || noTarget || event)); }

        // The menu table's name for it (up to 8 letters).
        [[nodiscard]] static auto Is(const char* name) -> bool { return ::_strnicmp(name, "targetwi", 8) == 0; }
    };

    // Where the box goes: off the screen while it's hidden, and back where the game last had it.
    class TargetBoxPlace
    {
    public:
        static constexpr int16_t kAway = -4000;
        struct Move
        {
            bool wanted{false};
            int16_t x{0}, y{0};
        };
        // `window`: the box's (the game makes a new one, at its own place, as it opens). `script`: a game script has put its own
        // name and HP there (a hooked fish's), which nothing else shows.
        auto Next(uintptr_t window, int16_t x, int16_t y, bool shown, bool script) -> Move
        {
            if (window != window_)
                window_ = window, known_ = false;
            const bool away = x == kAway && y == kAway;
            if (!away)
                gameX_ = x, gameY_ = y, known_ = true;
            if (shown || script)
                return away && known_ ? Move{true, gameX_, gameY_} : Move{};
            return away ? Move{} : Move{true, kAway, kAway};
        }

    private:
        uintptr_t window_{0};
        int16_t gameX_{0}, gameY_{0};
        bool known_{false};
    };
} // namespace farplaneui
