/**
 * Farplane UI - packets the server sent twice.
 *
 * When the client's answer is lost or late, the server sends its last buffer again. The game drops the second copy, but
 * Ashita and Tsunagi hand it to plugins, so a hit in it was counted twice. A resent packet is the same byte for byte,
 * with the same sequence number (the u16 at +2). A real second hit has a later one.
 *
 * Only packets that report something happening are checked. The rest carry a state, and reading one twice changes nothing.
 * Headless: tools/test_packetrepeat.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_PACKETREPEAT_HPP_INCLUDED
#define FARPLANEUI_PACKETREPEAT_HPP_INCLUDED
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace farplaneui::packetrepeat
{
    constexpr uint16_t kZoneIn        = 0x00A;
    constexpr uint16_t kAction        = 0x028;
    constexpr uint16_t kBattleMessage = 0x029;
    constexpr uint16_t kPointsMessage = 0x02D;

    class Filter
    {
        // The server only sends its last buffer again, so a few buffers' worth is enough.
        static constexpr size_t kKept = 256;
        std::array<uint64_t, kKept> seen_{}; // 0: empty
        size_t next_{0};

        static auto Hash(uint32_t size, const uint8_t* data) -> uint64_t // FNV-1a
        {
            uint64_t h = 14695981039346656037ull;
            for (uint32_t i = 0; i < size; ++i)
                h = (h ^ data[i]) * 1099511628211ull;
            return h != 0 ? h : 1;
        }

    public:
        // True for a packet already seen since the last zone-in. Call it once for each packet, as it arrives.
        auto Repeated(uint16_t id, uint32_t size, const uint8_t* data) -> bool
        {
            if (id == kZoneIn)
            {
                seen_.fill(0); // the new zone's server counts from its own number
                return false;
            }
            if ((id != kAction && id != kBattleMessage && id != kPointsMessage) || data == nullptr || size == 0)
                return false;
            const uint64_t h = Hash(size, data);
            if (std::find(seen_.begin(), seen_.end(), h) != seen_.end())
                return true;
            seen_[next_] = h;
            next_        = (next_ + 1) % kKept;
            return false;
        }
    };
} // namespace farplaneui::packetrepeat

#endif
