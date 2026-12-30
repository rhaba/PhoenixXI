// Tests for src/lettering.hpp: which letters a name gets.
#include "lettering.hpp"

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
    using namespace farplaneui::lettering;

    check(For(Style::Classic, false) == Style::Classic, "a player or NPC gets the chosen letters");
    check(For(Style::Classic, true) == Style::Farplane, "a monster keeps FarplaneUI's");
    check(For(Style::Farplane, false) == Style::Farplane, "not chosen: nobody gets Classic");
    check(FromInt(0) == Style::Farplane && FromInt(1) == Style::Classic, "saved settings");
    check(FromInt(-1) == Style::Farplane && FromInt(7) == Style::Farplane, "a broken setting is the default");
    Style s = Style::Farplane;
    for (int i = 0; i < kStyles; ++i)
        check(FromName(kNames[i], s) && static_cast<int>(s) == i, std::string("by name: ") + kNames[i]);
    check(!FromName("comic", s) && s == Style::Classic, "an unknown name changes nothing");

    if (failures == 0)
        std::printf("lettering: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
