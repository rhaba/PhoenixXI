// Headless test for src/questtext.hpp (the quest panel's empty text).
#include "questtext.hpp"

#include <cstdio>
#include <string_view>

using farplaneui::questtext::Empty;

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
    auto SaysZone(const char* text) -> bool { return std::string_view(text).find("Zone once") != std::string_view::npos; }
}

int main(void)
{
    Check(SaysZone(Empty(true, false, false)), "before the server has sent a quest log, it says to zone");
    Check(!SaysZone(Empty(true, false, true)), "once the log has come, it doesn't ask for another zone");
    Check(std::string_view(Empty(true, true, true)).find("Nothing tracked") == 0, "accepted quests with none tracked");
    Check(std::string_view(Empty(false, false, true)) == "No quest data.", "no quest data comes first");
    std::printf("questtext: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
