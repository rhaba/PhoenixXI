#pragma once
// When a party member has died (pure, tested headless by tools/test_partydeath.cpp).
//
// 0 HP alone doesn't say so. While a member is between zones the server lists them (0x0DD) with 0 HP, and with the zone they
// left, so they still look like someone in yours; what is missing is their place among the zone's characters, the index.
// Phoenix: GP_SERV_COMMAND_GROUP_LIST and CParty::ReloadParty (src/map/party.cpp).

#include "packets.hpp"

#include <array>
#include <cstdint>

namespace farplaneui
{
    class PartyDeaths
    {
        std::array<uint32_t, 18> alive_{}; // the members (an alliance's worth) last heard of alive here, 0: a free place

        auto Place(uint32_t id) -> uint32_t*
        {
            for (uint32_t& a : alive_)
                if (a == id)
                    return &a;
            return nullptr;
        }

    public:
        // True once for each death: someone who was alive in the zone, and still is in the zone, at 0 HP.
        auto Died(const packets::PartyMember& m) -> bool
        {
            if (m.who == 0)
                return false;
            uint32_t* const known = Place(m.who);
            if (m.index != 0 && m.hp > 0)
            {
                if (uint32_t* const free = known != nullptr ? known : Place(0); free != nullptr)
                    *free = m.who;
                return false;
            }
            if (known == nullptr)
                return false;
            *known = 0;
            return m.index != 0;
        }
        // You changed zones: who is alive is heard again.
        void Forget(void) { alive_ = {}; }
    };
} // namespace farplaneui
