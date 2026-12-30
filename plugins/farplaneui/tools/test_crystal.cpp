// Tests for src/crystal.hpp: which items open synthesis, when Ctrl+I is pressed, and that no key is left down.
#include "crystal.hpp"

#include <cstdio>
#include <vector>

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
} // namespace

int main()
{
    using namespace farplaneui::crystal;
    Check(Is(4096) && Is(4103) && Is(4238) && Is(4245), "the crystals and their HQ kinds");
    Check(!Is(0) && !Is(4095) && !Is(4104) && !Is(4237) && !Is(4246), "clusters and everything else are used as before");

    Check(HowToOpen("") == Open::Press, "no menu: the shortcut");
    Check(HowToOpen("menu    inventor") == Open::Already && HowToOpen("menu    menuwind") == Open::Already, "the item list or the main menu: no key");
    Check(HowToOpen("menu    shop") == Open::Busy, "another menu: nothing is pressed");

    Keys k;
    Check(!k.Active() && k.Next(1, true) == Key::None, "idle sends nothing");
    k.Start(1000);
    std::vector<Key> sent;
    std::vector<uint64_t> when;
    for (uint64_t t = 1000; t < 1600; t += 16)
        if (const Key e = k.Next(t, true); e != Key::None)
            sent.push_back(e), when.push_back(t);
    Check(sent == std::vector<Key>{Key::CtrlDown, Key::LetterDown, Key::LetterUp, Key::CtrlUp}, "Ctrl down, I down, I up, Ctrl up, once");
    for (size_t i = 1; i < when.size(); ++i)
        Check(when[i] - when[i - 1] >= kHoldMs, "each long enough for the game to read");
    Check(!k.Active(), "and done");

    k.Start(2000);
    Check(k.Next(2060, true) == Key::CtrlDown && k.Next(2061, false) == Key::BothUp && !k.Active(), "the game loses the keyboard: both keys up");
    k.Start(3000);
    Check(k.Next(3001, false) == Key::None && !k.Active(), "before any key: nothing to let go");
    k.Start(4000);
    k.Next(4060, true);
    k.Next(4120, true);
    Check(k.Stop() == Key::BothUp && k.Stop() == Key::None, "stopped half way: let go once");
    return failures == 0 ? 0 : 1;
}
