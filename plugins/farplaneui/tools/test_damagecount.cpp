// Headless test for src/damagecount.hpp (what the damage meter counts).
#include "damagecount.hpp"

#include <cstdio>

using namespace farplaneui;

namespace
{
    int failures = 0;
    void Check(bool ok, const char* what)
    {
        if (!ok)
        {
            ++failures;
            std::printf("FAIL: %s\n", what);
        }
    }
}

int main(void)
{
    // A monster's attack countered for 15, as a Phoenix server sent it on 2026-12-29.
    constexpr uint8_t kCountered[] = {0x28, 0x14, 0x00, 0x00, 0x27, 0x22, 0x50, 0x07, 0x01, 0x01, 0x44, 0x18, 0xdd, 0x1a, 0x0c, 0x00,
        0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x7f, 0x78, 0x00, 0x42, 0x00, 0x00};
    action::Packet p;
    action::Decode(kCountered, sizeof(kCountered), p);
    Check(p.targetsDecoded == 1 && p.targets[0].id == 1 && p.targets[0].count == 1, "the packet is one attack on player 1");
    Check(damagecount::Countered(p.ActionOf(p.targets[0], 0)) == 15, "the packet's counter did 15 damage");

    action::Action a;
    a.hasSpikes     = true;
    a.spikesMessage = 33;
    a.spikesParam   = 15;
    Check(damagecount::Countered(a) == 15, "a counter's damage counts for the one who countered");
    a.spikesMessage = 14;
    a.spikesParam   = 1;
    Check(damagecount::Countered(a) == 0, "a counter that took a shadow is no damage");
    a.spikesMessage = 44;
    a.spikesParam   = 9;
    Check(damagecount::Countered(a) == 0, "spike spells are not counted");
    a.hasSpikes     = false;
    a.spikesMessage = 33;
    Check(damagecount::Countered(a) == 0, "no spikes part, no counter");

    std::printf("damagecount: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
