// Tests for src/skillup.cpp: which monsters raise a skill, by Phoenix's rule, and reading skillup.dat.
#include "skillup.hpp"
#include "zonemap.hpp"

#include <cmath>
#include <cstdio>
#include <sstream>

using namespace farplaneui::skillup;

namespace
{
    int failures = 0;
    void Check(bool ok, const char* what)
    {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what);
            ++failures;
        }
    }
    constexpr int kWar = 1, kWhm = 3, kSword = 3, kHealing = 33;

    // Rank 1's cap is level * 3, every other rank's level * 2. WAR has rank 1 in Sword, WHM none.
    auto Made(const char* monsters) -> std::string
    {
        std::string s = "# test\nV\t1\n";
        for (int l = 1; l <= 99; ++l)
        {
            s += "C\t" + std::to_string(l) + "\t" + std::to_string(l * 3);
            for (int r = 2; r <= 12; ++r)
                s += "\t" + std::to_string(l * 2);
            s += "\n";
        }
        s += "R\t3\t1";
        for (int j = 2; j <= 22; ++j)
            s += "\t0";
        return s + "\n" + monsters;
    }
    auto Zones(const std::vector<ZoneMatch>& found) -> std::string
    {
        std::string s;
        for (const auto& z : found)
        {
            s += std::to_string(z.zone) + ":";
            for (const auto& m : z.monsters)
                s += m.monster->name + (m.sometimes ? "? " : " ");
        }
        return s;
    }

    void Rule(void)
    {
        Db db;
        std::istringstream in(Made("Z\t100\nM\tWorm\t1\t4\t0\t5\t1,2,3\nM\tBee\t9\t11\t2\t3\t1,2,3;-4,5,-6\nM\tOrc\t12\t13\t3\t2\t0,0,0\r\n"
                                   "Z\t101\nM\tCrab\t10\t10\t0\t1\t0,0,0\nM\tGiant\t40\t45\t1\t1\t0,0,0\n"));
        Check(db.Parse(in), "a good file is read");

        // Skill 28 of 60 at level 20: a level 9 monster's cap is 27, a level 10's is 30.
        const Need n = db.NeedFor(kSword, kWar, 20, 28);
        Check(n.cap == 60, "the cap is the job's at your level");
        Check(n.minLevel == 10, "a level 10 monster is the first whose cap is above the skill");
        Check(db.NeedFor(kSword, kWar, 20, 30).minLevel == 11, "a cap equal to the skill doesn't raise it");
        Check(db.NeedFor(kSword, kWar, 20, 59).minLevel == 20, "one below the cap needs a monster of your level");
        Check(db.NeedFor(kSword, kWar, 20, 60).minLevel == 0, "at the cap nothing raises it");
        Check(db.NeedFor(kSword, kWhm, 20, 0).cap == 0 && db.NeedFor(kSword, kWhm, 20, 0).minLevel == 0, "a job without the skill can't raise it");

        Filter f;
        Check(Zones(db.Find(kSword, kWar, 20, 28, f)) == "101:Crab 100:Bee? Orc ", "easiest zone and monster first; the Worm is too low, the Giant too high");
        f.always = true;
        Check(Zones(db.Find(kSword, kWar, 20, 28, f)) == "101:Crab 100:Orc ", "always: not the Bee, whose level 9 ones don't raise it");
        f.always = false, f.noAggro = true;
        Check(Zones(db.Find(kSword, kWar, 20, 28, f)) == "101:Crab 100:Bee? ", "no aggro leaves out the Orc");
        f.noAggro = false, f.noLink = true;
        Check(Zones(db.Find(kSword, kWar, 20, 28, f)) == "101:Crab ", "no links leaves out the Bee and the Orc");
        Check(db.Find(kSword, kWar, 20, 60, Filter{}).empty(), "nothing at the cap");

        f = Filter{};
        f.over = 25;
        const auto far = db.Find(kSword, kWar, 20, 59, f);
        Check(Zones(far) == "101:Giant ", "one below the cap: only monsters of your level and up");
        Check(!far.empty() && std::fabs(far[0].monsters[0].gain - AverageGain(1)) < 1e-9, "a higher monster counts as your own level: no more skill from it");
        const auto bee = db.Find(kSword, kWar, 20, 28, Filter{});
        Check(bee.size() == 2 && bee[1].monsters[0].monster->places.size() == 2 && bee[1].monsters[0].monster->places[1].x == -4.0f, "every place is read");
    }

    void Gain(void)
    {
        Check(AverageGain(0) == 0.0 && AverageGain(-3) == 0.0, "no gain at or past the cap");
        Check(std::fabs(AverageGain(1) - 1.2) < 1e-9, "1 to 4 above: a tenth, and one more a fifth of the time");
        Check(std::fabs(AverageGain(5) - (1 + 0.3 + 0.3 * 0.2)) < 1e-9, "5 above: the next tier");
        Check(std::fabs(AverageGain(20) - (1 + 0.9 + 0.9 * 0.7 + 0.9 * 0.7 * 0.5 + 0.9 * 0.7 * 0.5 * 0.3)) < 1e-9, "20 above: five tenths at most");
        Check(AverageGain(200) == AverageGain(20), "and no more past that");
    }

    void Rejects(void)
    {
        const char* const bad[] = {"M\tWorm\t1\t4\t0\t5\t1,2,3\n", "Z\t100\nM\tWorm\t4\t1\t0\t5\t1,2,3\n", "Z\t100\nM\tWorm\t1\t4\t0\t5\t1,2\n",
            "Z\t100\nM\tWorm\t1\t4x\t0\t5\t1,2,3\n", "Z\t0\n", "Q\t1\n", ""};
        for (const char* text : bad)
        {
            Db db;
            std::istringstream in(Made(text));
            Check(!db.Parse(in) && !db.Status().empty() && db.Cap(kSword, kWar, 10) == 0, "a damaged file is refused, says why and leaves nothing behind");
        }
        Db db;
        std::istringstream other("V\t2\n"), none("C\t1\n");
        Check(!db.Parse(other), "another version's file is refused");
        Check(!db.Parse(none), "a file without a version is refused");
        Check(!db.Load("no such file"), "a missing file is refused");
    }

    void Shipped(void)
    {
        Db db;
        Check(db.Load(FARPLANE_SOURCE_DIR "/assets/skillup.dat"), "the shipped file is read");
        // Phoenix's data/skills.yaml: B at level 10 is 31; A+ is 33.
        Check(db.Cap(kSword, kWar, 10) == 31, "WAR's sword cap at 10 is B's 31");
        Check(db.Cap(kHealing, kWhm, 10) == 33, "WHM's healing cap at 10 is A+'s 33");
        Check(db.Cap(2, 6, 10) == db.Cap(kSword, 7, 10), "THF's dagger is the era's A (same cap as A+ at 10)");
        Check(db.Cap(1, 18, 10) == 31, "PUP's hand-to-hand is the era's B+, not A+");
        for (const Skill& s : Skills())
        {
            int jobs = 0;
            for (int j = 1; j <= Db::kJobs; ++j)
                jobs += db.Cap(s.id, j, 75) > 0 ? 1 : 0;
            Check(jobs > 0, s.name); // every skill offered has a job that raises it
        }
        // A new level 5 Warrior with no skill can start in the starting zones.
        const auto found = db.Find(kSword, kWar, 5, 0, Filter{});
        bool ronfaure = false;
        for (const auto& z : found)
            ronfaure |= z.zone == 100;
        Check(ronfaure, "West Ronfaure is offered to a level 5 Warrior");
        // At 75 one short of the cap, only monsters of 75 and up.
        const int cap = db.Cap(kSword, kWar, 75);
        const auto high = db.Find(kSword, kWar, 75, cap - 1, Filter{});
        Check(!high.empty(), "level 75, one below the cap: something still raises it");
        for (const auto& z : high)
            for (const auto& m : z.monsters)
                Check(m.monster->maxLevel >= 75 && m.monster->maxLevel <= 80, "and it is level 75 to 80");
    }

    void Maps(void)
    {
        using namespace farplaneui;
        // Two floors of one zone on pages of the same size, and a page of its far corner.
        const std::vector<zonemap::Page> pages = {{1, 0, 0.5f, -256, -256}, {2, 1, 0.5f, -256, -256}, {3, 2, 0.5f, 144, -256}};
        float u = 0, v = 0;
        Check(zonemap::Place(pages[0], 0, 0, u, v) && u == 256 && v == 256, "the world's middle is the page's");
        Check(zonemap::Place(pages[0], 100, 100, u, v) && u == 306 && v == 206, "east is right, north is up");
        Check(!zonemap::Place(pages[0], 600, 0, u, v), "a place past the edge is off the page");
        const std::vector<Point> places = {{0, 0, 0}, {10, 0, 0}, {600, 0, 0}};
        Check(zonemap::BestPage(pages, places, {}) == 0, "floors not known: the page that fits the most places, first of equals");
        Check(zonemap::BestPage(pages, places, {1, 1, 2}) == 1, "floors known: the page of the floor most are on");
        Check(zonemap::BestPage({}, places, {}) == 0, "no pages");
    }
} // namespace

int main()
{
    Rule();
    Gain();
    Rejects();
    Shipped();
    Maps();
    if (failures == 0)
        std::printf("skillup: ok\n");
    return failures == 0 ? 0 : 1;
}
