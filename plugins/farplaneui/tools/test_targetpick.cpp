// Which target the target bar shows (src/targetpick.hpp).
#include "targetpick.hpp"

#include <cstdio>

using farplaneui::targetpick::Choose;
using farplaneui::targetpick::CleanName;
using farplaneui::targetpick::Entry;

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
} // namespace

int main(void)
{
    const Entry none{}, mob{100, true, true}, other{200, true, true};
    auto p = Choose(false, none, none);
    Check(p.index == 0 && !p.unlisted, "nothing targeted");
    p = Choose(false, mob, none);
    Check(p.entry == 0 && p.index == 100 && !p.unlisted, "a listed target");
    p = Choose(false, mob, other);
    Check(p.index == 100, "the second entry is old when nothing is being picked");
    p = Choose(true, other, mob);
    Check(p.entry == 1 && p.index == 100, "picking: the main target stays");
    p = Choose(true, other, none);
    Check(p.entry == 0 && p.index == 200, "picking with no main target: the pick");
    p = Choose(false, Entry{0, true, false}, none);
    Check(p.index == 0 && p.unlisted, "targeted without an index");
    p = Choose(false, Entry{2304, true, false}, none);
    Check(p.index == 0 && p.unlisted, "an index past the list");
    p = Choose(false, Entry{500, true, false}, none);
    Check(p.index == 0 && p.unlisted, "an empty slot of the list");
    p = Choose(false, Entry{500, false, false}, none);
    Check(p.index == 0 && !p.unlisted, "an entry left from a target that's gone");
    Check(CleanName("Door:House", 49) == "Door:House", "a name as the game has it");
    Check(CleanName("abcdef", 3) == "abc", "no further than its field");
    Check(CleanName("", 49).empty() && CleanName("   ", 49).empty(), "no name");
    Check(CleanName("a\x01z", 49).empty() && CleanName("\x90\x20", 49).empty(), "not a name");
    std::printf(failures == 0 ? "targetpick: ok\n" : "targetpick: %d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
