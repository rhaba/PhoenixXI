#include "skillup.hpp"

#include <algorithm>
#include <charconv>
#include <fstream>

namespace farplaneui::skillup
{
    namespace
    {
        auto Split(const std::string& s, char by) -> std::vector<std::string>
        {
            std::vector<std::string> out;
            size_t from = 0;
            for (size_t at = s.find(by); at != std::string::npos; from = at + 1, at = s.find(by, from))
                out.push_back(s.substr(from, at - from));
            out.push_back(s.substr(from));
            return out;
        }
        // The whole field as a number between lo and hi.
        auto Number(const std::string& s, int lo, int hi, int& out) -> bool
        {
            int v              = 0;
            const char* const e = s.data() + s.size();
            const auto r       = std::from_chars(s.data(), e, v);
            if (r.ec != std::errc{} || r.ptr != e || v < lo || v > hi)
                return false;
            out = v;
            return true;
        }
        auto ReadMonster(const std::vector<std::string>& f, Monster& m) -> bool
        {
            constexpr int kFar = 100000; // no zone is this wide
            if (f.size() != 7 || f[1].empty() || !Number(f[2], 1, 255, m.minLevel) || !Number(f[3], m.minLevel, 255, m.maxLevel) ||
                !Number(f[4], 0, 255, m.flags) || !Number(f[5], 1, 4096, m.spawns))
                return false;
            m.name = f[1];
            for (const std::string& place : Split(f[6], ';'))
            {
                const auto p = Split(place, ',');
                int x = 0, y = 0, z = 0;
                if (p.size() != 3 || !Number(p[0], -kFar, kFar, x) || !Number(p[1], -kFar, kFar, y) || !Number(p[2], -kFar, kFar, z))
                    return false;
                m.places.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
            }
            return true;
        }
    } // namespace

    auto Skills(void) -> const std::vector<Skill>&
    {
        static const std::vector<Skill> all = {{1, "Hand-to-Hand", Way::Hit}, {2, "Dagger", Way::Hit}, {3, "Sword", Way::Hit},
            {4, "Great Sword", Way::Hit}, {5, "Axe", Way::Hit}, {6, "Great Axe", Way::Hit}, {7, "Scythe", Way::Hit}, {8, "Polearm", Way::Hit},
            {9, "Katana", Way::Hit}, {10, "Great Katana", Way::Hit}, {11, "Club", Way::Hit}, {12, "Staff", Way::Hit}, {25, "Archery", Way::Hit},
            {26, "Marksmanship", Way::Hit}, {27, "Throwing", Way::Hit}, {28, "Guard", Way::Defend}, {29, "Evasion", Way::Defend},
            {30, "Shield", Way::Defend}, {31, "Parrying", Way::Defend}, {32, "Divine Magic", Way::Cast}, {33, "Healing Magic", Way::SelfCast},
            {34, "Enhancing Magic", Way::SelfCast}, {35, "Enfeebling Magic", Way::Cast}, {36, "Elemental Magic", Way::Cast},
            {37, "Dark Magic", Way::Cast}, {38, "Summoning Magic", Way::SelfCast}, {39, "Ninjutsu", Way::SelfCast}, {40, "Singing", Way::SelfCast},
            {41, "String Instrument", Way::SelfCast}, {42, "Wind Instrument", Way::SelfCast}, {43, "Blue Magic", Way::Cast}};
        return all;
    }

    auto AverageGain(int diff) -> double
    {
        if (diff <= 0)
            return 0.0;
        // One tenth, then up to four more, each on a roll that gets harder as the tier drops (TrySkillUP).
        constexpr double kChance[] = {0.0, 0.2, 0.3, 0.5, 0.7, 0.9};
        double average = 1.0, reach = 1.0;
        for (int more = 0, tier = std::min(1 + diff / 5, 5); more < 4 && tier > 0; ++more, --tier)
        {
            reach *= kChance[tier];
            average += reach;
        }
        return average;
    }

    void Db::Clear(void)
    {
        caps_  = {};
        ranks_ = {};
        zones_.clear();
    }

    auto Db::Parse(std::istream& in) -> bool
    {
        Clear();
        std::vector<Monster>* zone = nullptr;
        bool versioned = false;
        int levels = 0, line = 0;
        std::string s;
        const auto fail = [&](const std::string& why) {
            Clear();
            status_ = "skill-up data line " + std::to_string(line) + ": " + why;
            return false;
        };
        while (std::getline(in, s))
        {
            ++line;
            if (!s.empty() && s.back() == '\r')
                s.pop_back();
            if (s.empty() || s[0] == '#')
                continue;
            const auto f = Split(s, '\t');
            int id       = 0;
            if (f[0] == "V")
            {
                if (f.size() != 2 || !Number(f[1], kFormatVersion, kFormatVersion, id))
                    return fail("made for another version of FarplaneUI");
                versioned = true;
            }
            else if (!versioned)
                return fail("no format version");
            else if (f[0] == "C")
            {
                if (f.size() != kRanks + 2u || !Number(f[1], 1, kMaxLevel, id))
                    return fail("bad skill cap");
                for (size_t r = 1; r <= kRanks; ++r)
                    if (!Number(f[r + 1], 0, 0x7FFF, caps_[static_cast<size_t>(id)][r]))
                        return fail("bad skill cap");
                ++levels;
            }
            else if (f[0] == "R")
            {
                if (f.size() != kJobs + 2u || !Number(f[1], 1, kMaxSkill - 1, id))
                    return fail("bad skill rank");
                for (size_t j = 1; j <= kJobs; ++j)
                    if (!Number(f[j + 1], 0, kRanks, ranks_[static_cast<size_t>(id)][j]))
                        return fail("bad skill rank");
            }
            else if (f[0] == "Z")
            {
                if (f.size() != 2 || !Number(f[1], 1, 1023, id))
                    return fail("bad zone");
                zone = &zones_[static_cast<uint32_t>(id)];
            }
            else if (f[0] == "M")
            {
                Monster m;
                if (zone == nullptr || !ReadMonster(f, m))
                    return fail("bad monster");
                zone->push_back(std::move(m));
            }
            else
                return fail("unknown record " + f[0]);
        }
        if (levels != kMaxLevel || zones_.empty())
            return fail("the file is incomplete");
        status_ = std::to_string(zones_.size()) + " zones";
        return true;
    }

    auto Db::Load(const std::string& path) -> bool
    {
        std::ifstream in(path, std::ios::binary);
        if (!in)
        {
            Clear();
            status_ = "cannot open " + path;
            return false;
        }
        return Parse(in);
    }

    auto Db::Cap(int skill, int job, int level) const -> int
    {
        if (skill < 1 || skill >= kMaxSkill || job < 1 || job > kJobs || level < 1)
            return 0;
        const int rank = ranks_[static_cast<size_t>(skill)][static_cast<size_t>(job)];
        return rank == 0 ? 0 : caps_[static_cast<size_t>(std::min(level, kMaxLevel))][static_cast<size_t>(rank)];
    }

    auto Db::NeedFor(int skill, int job, int level, int current) const -> Need
    {
        Need n;
        n.cap = Cap(skill, job, level);
        for (int l = 1; l <= level && n.minLevel == 0; ++l)
            if (Cap(skill, job, l) > current)
                n.minLevel = l;
        return n;
    }

    auto Db::Find(int skill, int job, int level, int current, const Filter& f) const -> std::vector<ZoneMatch>
    {
        std::vector<ZoneMatch> out;
        const Need need = NeedFor(skill, job, level, current);
        if (need.minLevel == 0)
            return out;
        const int most = level + std::max(0, f.over);
        for (const auto& [id, monsters] : zones_)
        {
            ZoneMatch z;
            z.zone = id;
            for (const Monster& m : monsters)
            {
                const bool sometimes = m.minLevel < need.minLevel;
                if (m.maxLevel < need.minLevel || m.maxLevel > most || (sometimes && f.always) ||
                    (f.noAggro && (m.flags & Monster::Aggro) != 0) || (f.noLink && (m.flags & Monster::Link) != 0))
                    continue;
                const int from = std::min(level, std::max(m.minLevel, need.minLevel));
                z.monsters.push_back({&m, sometimes, AverageGain(Cap(skill, job, from) - current)});
            }
            if (z.monsters.empty())
                continue;
            std::stable_sort(z.monsters.begin(), z.monsters.end(), [](const Match& a, const Match& b) {
                return a.monster->maxLevel != b.monster->maxLevel ? a.monster->maxLevel < b.monster->maxLevel : a.monster->spawns > b.monster->spawns;
            });
            out.push_back(std::move(z));
        }
        std::stable_sort(out.begin(), out.end(),
            [](const ZoneMatch& a, const ZoneMatch& b) { return a.monsters.front().monster->maxLevel < b.monsters.front().monster->maxLevel; });
        return out;
    }
} // namespace farplaneui::skillup
