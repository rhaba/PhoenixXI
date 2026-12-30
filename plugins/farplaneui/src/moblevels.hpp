#pragma once

// The exact level of single monsters, learned as the game shows it to you: the answer to a /check (packet 0x029) and a
// widescan (0x0F4). The mob data only has a range per spawn ("1-4"), which rates every one of them as its strongest.
// Nothing is sent: a monster you never checked or scanned keeps its range.
//
// A spawn point keeps its index when the monster respawns, at a new level, so a level is forgotten once the monster is
// seen dead, or hasn't been seen for as long as a common respawn takes.

#include "aggrocolor.hpp"
#include "checker.hpp"
#include "packets.hpp"

#include <cstdint>
#include <iterator>
#include <unordered_map>

namespace farplaneui
{
    class MobLevels
    {
    public:
        static constexpr uint16_t kFirstNonMonsterIndex = 0x400;
        static constexpr uint64_t kUnseenMs = 5 * 60 * 1000;
        static constexpr int kMaxLevel      = 200; // above any monster: a larger one is not a level

        struct Known
        {
            int level{0};                          // 0: only the rating is known (the check said "???")
            aggro::Con rating{aggro::Con::Unknown}; // the server's own, from a /check
            int ratedAt{0};                        // your level at that check
            uint64_t seenMs{0};
        };

        static auto Wants(const packets::Packet& in) -> bool
        {
            return in.Zoning() || in.As<packets::BattleMessage>() != nullptr || in.As<packets::Widescan>() != nullptr;
        }

        void Packet(const packets::Packet& in, int playerLevel, uint64_t nowMs)
        {
            if (in.Zoning())
                known_.clear();
            else if (const auto* scan = in.As<packets::Widescan>(); scan != nullptr)
                Scanned(scan->index, scan->level, nowMs);
            else if (const auto* m = in.As<packets::BattleMessage>(); m != nullptr)
                Checked(m->targetIndex, static_cast<int32_t>(m->param), m->value, m->rawMessage, playerLevel, nowMs);
        }

        // look(index, hp) says whether the game is drawing that monster, and if so fills in its HP percent.
        template <typename Look>
        void Watch(uint64_t nowMs, Look&& look)
        {
            for (auto it = known_.begin(); it != known_.end();)
            {
                int hp             = 0;
                const bool visible = look(it->first, hp);
                if (visible)
                    it->second.seenMs = nowMs;
                const bool gone = visible ? hp == 0 : nowMs - it->second.seenMs > kUnseenMs;
                it              = gone ? known_.erase(it) : std::next(it);
            }
        }

        auto Find(uint16_t index) const -> const Known*
        {
            const auto it = known_.find(index);
            return it != known_.end() ? &it->second : nullptr;
        }

        // The mob data's facts, narrowed to what is known about this one.
        auto Narrow(uint16_t index, aggro::MobFacts facts) const -> aggro::MobFacts
        {
            if (const Known* k = Find(index); k != nullptr)
            {
                if (k->level > 0)
                    facts.minLevel = facts.maxLevel = k->level;
                facts.rating  = k->rating;
                facts.ratedAt = k->ratedAt;
            }
            return facts;
        }

    private:
        static auto IsMonsterIndex(uint16_t index) -> bool { return index != 0 && index < kFirstNonMonsterIndex; }

        void Scanned(uint16_t index, int level, uint64_t nowMs)
        {
            if (!IsMonsterIndex(index) || level <= 0)
                return;
            Known& k = known_[index];
            if (k.level != level)
                k = Known{level};
            k.seenMs = nowMs;
        }
        // Message 0x029 is many things; only a check has one of its conditions with a difficulty, or "impossible to gauge".
        void Checked(uint16_t index, int level, uint32_t type, uint16_t condition, int playerLevel, uint64_t nowMs)
        {
            constexpr uint16_t kImpossibleToGauge = 0xF9;
            const bool rated = checker::Find(checker::kTypes, type) != nullptr && checker::Find(checker::kConditions, condition) != nullptr;
            if (!IsMonsterIndex(index) || (!rated && condition != kImpossibleToGauge))
                return;
            const bool hasLevel = level > 0 && level <= kMaxLevel;
            if (!rated && !hasLevel)
                return;
            Known& k = known_[index]; // a check without the level keeps a widescan's
            if (hasLevel)
                k.level = level;
            k.rating  = rated ? aggro::ConOfCheck(type) : aggro::Con::Unknown;
            k.ratedAt = playerLevel;
            k.seenMs  = nowMs;
        }

        std::unordered_map<uint16_t, Known> known_;
    };
} // namespace farplaneui
