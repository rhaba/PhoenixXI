// Headless test for src/loginwatch.hpp: FarplaneUI leaves the screen at a logout and not at a zone change, and each
// character who comes in is noticed.
#include "loginwatch.hpp"

#include <cstdio>

namespace
{
    using namespace farplaneui;
    int failures = 0;

    void Check(const char* what, bool ok)
    {
        std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
        failures += ok ? 0 : 1;
    }

    void Title()
    {
        TitleWatch w;
        Check("in the world: shown", !w.LoggedOut(kInWorld, 1000));
        Check("between zones: shown", !w.LoggedOut(kBetweenZones, 2000) && !w.LoggedOut(kBetweenZones, 60000));
        Check("in the next zone: shown", !w.LoggedOut(kInWorld, 61000));

        // The status can read 0 for a few frames as a zone change starts, before the server's packet is seen.
        Check("a short 0 at a zone change: shown", !w.LoggedOut(kAtTitle, 62000) && !w.LoggedOut(kAtTitle, 62200) && !w.LoggedOut(kBetweenZones, 62250));
        Check("two short ones don't add up", !w.LoggedOut(kAtTitle, 62600) && !w.LoggedOut(kInWorld, 62700) && !w.LoggedOut(kAtTitle, 63200));

        Check("at the title screen: gone", w.LoggedOut(kAtTitle, 63200 + TitleWatch::kSettleMs));
        Check("still there: gone", w.LoggedOut(kAtTitle, 90000));
        Check("the next login loading: still gone", w.LoggedOut(kBetweenZones, 91000));
        Check("in the world again: shown at once", !w.LoggedOut(kInWorld, 92000));
        Check("a second logout: gone again", !w.LoggedOut(kAtTitle, 93000) && w.LoggedOut(kAtTitle, 93000 + TitleWatch::kSettleMs));
    }

    void Characters()
    {
        CharacterWatch w;
        Check("nobody yet", !w.CameIn(kAtTitle, 0) && !w.CameIn(kInWorld, 0));
        Check("an id before the world is there: not yet", !w.CameIn(kBetweenZones, 7));
        Check("the first character: once", w.CameIn(kInWorld, 7) && !w.CameIn(kInWorld, 7));
        Check("a zone change: no", !w.CameIn(kBetweenZones, 7) && !w.CameIn(kInWorld, 7));
        Check("the same one after a logout: no", !w.CameIn(kAtTitle, 0) && !w.CameIn(kInWorld, 7));
        Check("another one after a logout: once", !w.CameIn(kAtTitle, 0) && w.CameIn(kInWorld, 8) && !w.CameIn(kInWorld, 8));
        Check("and the first one again: once", w.CameIn(kInWorld, 7) && !w.CameIn(kInWorld, 7));
    }
} // namespace

int main()
{
    Title();
    Characters();
    std::printf("%s\n", failures == 0 ? "all passed" : "failed");
    return failures == 0 ? 0 : 1;
}
