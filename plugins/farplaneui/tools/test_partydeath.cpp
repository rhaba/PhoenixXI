// Tests for src/partydeath.hpp: a death is told once, and a member who changes zones isn't one.
#include "partydeath.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

int main()
{
    int failures = 0;
    const auto check = [&failures](bool ok, const std::string& what) {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    };
    using farplaneui::PartyDeaths;
    using farplaneui::packets::PartyMember;
    constexpr uint32_t kA = 0x101, kB = 0x102;

    PartyDeaths d;
    check(!d.Died({kA, 500, 0x400}) && !d.Died({kB, 700, 0x401}), "alive");
    check(!d.Died({kA, 1, 0x400}), "badly hurt");
    check(d.Died({kA, 0, 0x400}), "dead");
    check(!d.Died({kA, 0, 0x400}), "told once");
    check(!d.Died({kA, 60, 0x400}) && d.Died({kA, 0, 0x400}), "raised, and dead again");

    // Between zones: 0 HP and no index, in the zone they left.
    check(!d.Died({kB, 0, 0}), "leaving the zone");
    check(!d.Died({kB, 0, 0}), "still loading");
    check(!d.Died({kB, 0, 0x402}), "arrives, health not filled in yet");
    check(!d.Died({kB, 700, 0x402}) && d.Died({kB, 0, 0x402}), "back, and then dead");

    check(!d.Died({kA, 0, 0x400}), "already dead when first heard of");
    check(!d.Died({kA, 500, 0x400}), "alive again");
    d.Forget();
    check(!d.Died({kA, 0, 0x400}), "you changed zones");
    check(!d.Died({0, 0, 0x400}) && !d.Died({0, 5, 0x400}), "nobody");

    for (uint32_t i = 1; i <= 40; ++i)
        d.Died({i, 10, 1});
    check(d.Died({1, 0, 1}) && !d.Died({40, 0, 1}), "more people than an alliance has: the first ones");

    if (failures == 0)
        std::printf("partydeath: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
