// Tests for src/targetbox.hpp: when the game's target box is on the screen.
#include "targetbox.hpp"

#include <cstdio>

int main()
{
    int failures = 0;
    const auto check = [&failures](bool ok, const char* what) {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what);
            ++failures;
        }
    };
    using farplaneui::TargetBox;
    //                hide  bar    object none   event
    check(!TargetBox{true, true, false, false, false}.Shown(), "a monster or player: hidden");
    check(!TargetBox{true, true, true, false, false}.Shown(), "a door or home point: hidden, the bar names it");
    check(!TargetBox{true, true, false, true, false}.Shown(), "no target: hidden already when the next one comes");
    check(!TargetBox{true, true, false, false, true}.Shown(), "talking to somebody: hidden");
    check(!TargetBox{true, false, false, false, false}.Shown(), "the bar off, a monster: hidden as asked");
    check(TargetBox{true, false, true, false, false}.Shown(), "the bar off, a door: nothing else names it");
    check(TargetBox{true, false, false, false, true}.Shown(), "the bar off, an event: the game's own");
    check(TargetBox{false, true, true, true, true}.Shown() && TargetBox{false, true, false, false, false}.Shown(), "not asked to hide it: always shown");

    // Away and back: always by moving it, never by switching it off.
    using farplaneui::TargetBoxPlace;
    constexpr int16_t kAway = TargetBoxPlace::kAway;
    TargetBoxPlace p;
    const auto is = [](const TargetBoxPlace::Move& m, bool wanted, int16_t x, int16_t y) { return m.wanted == wanted && (!wanted || (m.x == x && m.y == y)); };
    check(is(p.Next(1, 700, 400, false, false), true, kAway, kAway), "opened by the game: off the screen");
    check(is(p.Next(1, kAway, kAway, false, false), false, 0, 0), "there already: left alone");
    check(is(p.Next(1, 710, 400, false, false), true, kAway, kAway), "put back by the game: away again");
    check(is(p.Next(1, kAway, kAway, true, false), true, 710, 400), "wanted again: where the game last had it");
    check(is(p.Next(1, 710, 400, true, false), false, 0, 0), "shown: left alone");
    check(is(p.Next(1, 710, 400, false, true), false, 0, 0), "a hooked fish's name and HP: left alone");
    check(is(p.Next(1, kAway, kAway, false, true), true, 710, 400), "and brought back for it");
    check(is(p.Next(2, kAway, kAway, true, false), false, 0, 0), "a new window: the old one's place isn't used");
    check(TargetBox::Is("targetwi") && TargetBox::Is("TARGETWI") && !TargetBox::Is("partywin") && !TargetBox::Is(""), "its name");
    if (failures == 0)
        std::printf("targetbox: ok\n");
    return failures == 0 ? 0 : 1;
}
