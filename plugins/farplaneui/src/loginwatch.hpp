/**
 * Farplane UI - whether a character is in the world, from the host's login status: a logout, unlike a zone change, takes
 * FarplaneUI off the screen, and the next character can be another one.
 * Headless: tools/test_loginwatch.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_LOGINWATCH_HPP_INCLUDED
#define FARPLANEUI_LOGINWATCH_HPP_INCLUDED
#pragma once

#include <cstdint>

namespace farplaneui
{
    // IPlayer::GetLoginStatus, on Ashita and Tsunagi (the SDK's Enums::LoginStatus).
    inline constexpr uint8_t kAtTitle = 0, kBetweenZones = 1, kInWorld = 2;

    class TitleWatch
    {
    public:
        // The status can read kAtTitle for a few frames as a zone change starts; the panels shouldn't blink then.
        static constexpr uint64_t kSettleMs = 500;

        // Once a frame; `nowMs` from any start. True from a logout until a character is in the world.
        auto LoggedOut(uint8_t status, uint64_t nowMs) -> bool
        {
            if (status != kAtTitle)
            {
                titleSince_ = 0;
                if (status == kInWorld)
                    out_ = false; // not at kBetweenZones: the next login loads as that, with the last character's panels
                return out_;
            }
            if (titleSince_ == 0)
                titleSince_ = nowMs;
            out_ = out_ || nowMs - titleSince_ >= kSettleMs;
            return out_;
        }

    private:
        uint64_t titleSince_{0}; // 0: not at the title screen
        bool out_{false};
    };

    class CharacterWatch
    {
    public:
        // Once a frame. True once for each character who comes in; not after a zone change, or for the same one again.
        auto CameIn(uint8_t status, uint32_t serverId) -> bool
        {
            if (status != kInWorld || serverId == 0 || serverId == last_)
                return false;
            last_ = serverId;
            return true;
        }

    private:
        uint32_t last_{0};
    };
} // namespace farplaneui

#endif // FARPLANEUI_LOGINWATCH_HPP_INCLUDED
