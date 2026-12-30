// Tests for src/data/skillchains.hpp's era marks (tools/gen_skillchains.py): which weapon skills the suggestions offer.
#include "data/skillchains.hpp"

#include <cstdio>

namespace
{
    int g_failed = 0;
    void Check(bool ok, const char* what)
    {
        if (!ok)
        {
            std::printf("FAIL: %s\n", what);
            ++g_failed;
        }
    }
    // -1 when the skill isn't in the table.
    auto InEra(int id) -> int
    {
        for (const auto& w : farplaneui::sc::kWeaponSkills)
            if (w.id == id)
                return w.inEra ? 1 : 0;
        return -1;
    }
} // namespace

auto main() -> int
{
    Check(InEra(42) == 1 && InEra(9) == 1, "the 75-era skills (Savage Blade, Asuran Fists)");
    Check(InEra(10) == 1 && InEra(43) == 1, "the relic skills (Final Heaven, Knights of Round)");
    Check(InEra(29) == 1 && InEra(188) == 1 && InEra(44) == 1, "the mythic skills, late ones too (Pyrrhic Kleos, Omniscience)");
    Check(InEra(15) == 1 && InEra(226) == 1 && InEra(224) == 1, "the merit skills (Shijin Spiral, Requiescat, Exenterator)");
    Check(InEra(14) == 0 && InEra(225) == 0 && InEra(220) == 0, "not the Empyrean skills (Victory Smite, Chant du Cygne, Wildfire)");
    Check(InEra(13) == 0 && InEra(30) == 0 && InEra(139) == 0, "not the Abyssea-era skills (Tornado Kick, Aeolian Edge, Blade: Yu)");
    Check(InEra(61) == 0 && InEra(175) == 0, "not the Ergon skills (Dimidiation, Exudation)");
    Check(InEra(62) == 0 && InEra(222) == 0 && InEra(227) == 0, "not the later ones (Fimbulvetr, Terminus, Knights of Rotund)");
    int in = 0, out = 0;
    for (const auto& w : farplaneui::sc::kWeaponSkills)
        (w.inEra ? in : out) += 1;
    Check(in == 168 && out == 47, "168 in the era, 47 out");
    if (g_failed == 0)
        std::printf("skillchain era tests passed\n");
    return g_failed == 0 ? 0 : 1;
}
