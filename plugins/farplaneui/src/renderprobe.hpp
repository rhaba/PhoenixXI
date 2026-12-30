#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace farplaneui::renderprobe
{
    enum Phase : size_t { Hook, Driver, Create, Capture, Setup, Target, Cast, Shadows, Restore, Front, Count };
    inline constexpr const char* Names[] = {"hook-work", "driver-SetRenderTarget", "state-create", "state-capture", "state-setup",
        "target", "cast", "shadows", "state-restore", "front"};
    struct Sample
    {
        uint64_t calls{0};
        double total{0}, peak{0};
        uint32_t peakFrame{0};
        void Add(double seconds, uint32_t frame)
        {
            ++calls;
            total += seconds;
            if (seconds > peak) { peak = seconds; peakFrame = frame; }
        }
    };
    struct Stats
    {
        std::array<Sample, Count> phases{};
        void Reset() { phases = {}; }
    };
    constexpr auto Active(bool enabled, bool faulted, bool installed) -> bool { return enabled && !faulted && installed; }

    // Plugins that copy the 3D scene for their own post-processing before our scene pass draws into it, so what we
    // draw there never reaches the screen (Phoenix Lighting on dgVoodoo: nameplates and the target ring vanished).
    // While one is loaded the scene extras step aside and nameplates and the target ring use their screen-space path.
    inline constexpr const char* SceneCopiers[] = {"phoenixlighting.dll"};
    constexpr auto SceneShown(bool active, bool sceneCopied) -> bool { return active && !sceneCopied; }
    // The back half of the Utsusemi shadows (behind your body) is drawn in the scene pass for its depth test. While a
    // plugin copies the scene it waits for DrawFront instead, else only the front half shows.
    constexpr auto ShadowBackInScene(bool sceneCopied) -> bool { return !sceneCopied; }

    // Which switch away from the scene target ends the world. The game can leave it partway through (a character's
    // picture for its shadow) and come back. Drawing at the first switch let the characters drawn afterwards cover the
    // nameplates in front of them. On VanaCore, which runs its shadows and lighting at the first blended draw into the
    // scene, it also left whatever came after without them.
    // Once a frame has gone from the scene to the back buffer, later frames wait for that switch. A frame without one
    // goes back to the first switch, so a game setup that never does it still gets its scene extras.
    class SceneEnd
    {
    public:
        // A switch from the scene target to another one. True when the scene extras should be drawn now.
        auto Leave(uint32_t frame, bool toBackBuffer) -> bool
        {
            if (!started_ || frame != frame_)
            {
                waits_    = started_ && reached_ && frame - frame_ == 1;
                previous_ = leaves_;
                started_  = true;
                frame_    = frame;
                leaves_   = 0;
                reached_  = false;
            }
            ++leaves_;
            reached_ = reached_ || toBackBuffer;
            return toBackBuffer || !waits_;
        }
        auto Waits(void) const -> bool { return waits_; }
        auto PreviousLeaves(void) const -> uint32_t { return previous_; } // in the last frame that left the scene

    private:
        bool started_{false}, reached_{false}, waits_{false};
        uint32_t frame_{0}, leaves_{0}, previous_{0};
    };
}
