// Tests for src/moblevels.hpp: a monster's own level and rating, learned from /check and widescan packets.
#include "moblevels.hpp"

#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{
    using farplaneui::MobLevels;
    namespace ag = farplaneui::aggro;
    namespace packets = farplaneui::packets;

    int failures = 0;
    void Check(bool ok, const char* what)
    {
        if (ok)
            return;
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", what);
    }

    constexpr uint16_t kDingBats = 0x123;
    constexpr uint32_t kEasyPrey = 0x42;
    constexpr uint16_t kNoCondition = 0xAE, kImpossible = 0xF9, kDefeated = 6;

    template <typename T>
    void Put(std::vector<uint8_t>& p, size_t at, T value) { std::memcpy(p.data() + at, &value, sizeof(value)); }

    void SendCheck(MobLevels& m, uint16_t index, int32_t level, uint32_t type, uint16_t message, int myLevel, uint64_t now = 0)
    {
        std::vector<uint8_t> p(0x1C);
        Put(p, 0x0C, level), Put(p, 0x10, type), Put(p, 0x16, index), Put(p, 0x18, message);
        m.Packet({packets::kBattleMessage, static_cast<uint32_t>(p.size()), p.data()}, myLevel, now);
    }
    void SendScan(MobLevels& m, uint16_t index, int8_t level, uint64_t now = 0)
    {
        std::vector<uint8_t> p(0x1C);
        Put(p, 0x04, index), Put(p, 0x06, level);
        m.Packet({packets::kWidescan, static_cast<uint32_t>(p.size()), p.data()}, 1, now);
    }
    auto Range(int low, int high) -> ag::MobFacts
    {
        ag::MobFacts f;
        f.known = true, f.minLevel = low, f.maxLevel = high;
        return f;
    }
    auto Hidden(uint16_t, int&) -> bool { return false; }
} // namespace

int main()
{
    const ag::MobFacts data = Range(1, 4);

    // The report: a level 1 monster of a 1-4 spawn, checked as easy prey, read "LV 1-4 TOUGH".
    {
        MobLevels m;
        Check(ag::ConOf(m.Narrow(kDingBats, data), 3) == ag::Con::Tough, "unchecked: rated by the top of its range");
        SendCheck(m, kDingBats, 1, kEasyPrey, kNoCondition, 3);
        const ag::MobFacts f = m.Narrow(kDingBats, data);
        Check(f.minLevel == 1 && f.maxLevel == 1, "checked: its own level, not the range");
        Check(ag::ConOf(f, 3) == ag::Con::EasyPrey, "checked: the server's rating");
        Check(m.Narrow(kDingBats + 1, data).maxLevel == 4, "the one beside it keeps the range");
        Check(ag::ConOf(f, 1) == ag::Con::EvenMatch, "your level changed since: rated by its level again");
    }
    // Widescan gives the level without a rating; a check without a level keeps it.
    {
        MobLevels m;
        SendScan(m, kDingBats, 2);
        Check(m.Narrow(kDingBats, data).maxLevel == 2 && ag::ConOf(m.Narrow(kDingBats, data), 2) == ag::Con::EvenMatch, "widescan: its level, rated");
        SendCheck(m, kDingBats, 0, kEasyPrey, kNoCondition, 5);
        Check(m.Narrow(kDingBats, data).maxLevel == 2 && ag::ConOf(m.Narrow(kDingBats, data), 5) == ag::Con::EasyPrey, "a check without a level keeps the scan's");
        SendScan(m, kDingBats, 4);
        Check(m.Find(kDingBats)->rating == ag::Con::Unknown, "a new level from widescan drops the old check");
    }
    // Only a check counts.
    {
        MobLevels m;
        SendCheck(m, kDingBats, 3, kEasyPrey, kDefeated, 3);
        SendCheck(m, kDingBats, 0, 0, kImpossible, 3);
        SendCheck(m, 0x500, 3, kEasyPrey, kNoCondition, 3);
        Check(m.Find(kDingBats) == nullptr, "another message, or impossible to gauge with no level, teaches nothing");
        Check(m.Find(0x500) == nullptr, "a player's index is not a monster");
        const uint8_t cut[8]{};
        m.Packet({packets::kBattleMessage, sizeof(cut), cut}, 3, 0);
        m.Packet({packets::kWidescan, 4, cut}, 3, 0);
        SendCheck(m, kDingBats, 80, 0, kImpossible, 75);
        Check(m.Narrow(kDingBats, data).maxLevel == 80, "impossible to gauge with a level: the level");
    }
    // The next spawn at that index can be another level.
    {
        MobLevels m;
        SendCheck(m, kDingBats, 1, kEasyPrey, kNoCondition, 3);
        m.Watch(1000, [](uint16_t, int& hp) { hp = 40; return true; });
        Check(m.Find(kDingBats) != nullptr, "alive in sight: kept");
        m.Watch(1000 + MobLevels::kUnseenMs, Hidden);
        Check(m.Find(kDingBats) != nullptr, "out of sight for a while: kept");
        m.Watch(1001 + MobLevels::kUnseenMs, Hidden);
        Check(m.Find(kDingBats) == nullptr, "out of sight too long: may be another by now");
        SendCheck(m, kDingBats, 1, kEasyPrey, kNoCondition, 3);
        m.Watch(1, [](uint16_t, int& hp) { hp = 0; return true; });
        Check(m.Find(kDingBats) == nullptr, "seen dead: forgotten");
        SendScan(m, kDingBats, 2);
        m.Packet({packets::kZoneIn, 0, nullptr}, 3, 0);
        Check(m.Find(kDingBats) == nullptr, "a new zone: forgotten");
    }
    // Every /check answer has its own rating.
    Check(ag::ConOfCheck(0x40) == ag::Con::TooWeak && ag::ConOfCheck(0x44) == ag::Con::EvenMatch && ag::ConOfCheck(0x47) == ag::Con::IncrediblyTough &&
              ag::ConOfCheck(0x3F) == ag::Con::Unknown && ag::ConOfCheck(0x48) == ag::Con::Unknown, "0x40 to 0x47 are the ratings, in order");
    // Too weak to attack you follows its own level.
    {
        MobLevels m;
        ag::MobFacts f = Range(50, 56);
        f.aggressive   = true;
        Check(ag::Classify(m.Narrow(kDingBats, f), 75, false) == ag::Stance::Attacks, "a range whose top attacks: red");
        SendScan(m, kDingBats, 50);
        Check(ag::Classify(m.Narrow(kDingBats, f), 75, false) == ag::Stance::Ignores, "its own level is too weak: green");
    }

    if (failures != 0)
    {
        std::fprintf(stderr, "%d moblevels check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    std::printf("moblevels: all checks passed\n");
    return EXIT_SUCCESS;
}
