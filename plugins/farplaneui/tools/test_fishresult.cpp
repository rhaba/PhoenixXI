// Tests for src/fishresult.hpp: which lines mean a cast came back empty.
#include "fishresult.hpp"

#include <cstdio>
#include <string>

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
} // namespace

auto main() -> int
{
    using namespace farplaneui::fishresult;
    Check(Classify("You didn't catch anything.") == Miss::Nothing, "nothing caught");
    Check(Classify("You lost your catch.") == Miss::Lost, "the fish got away");
    Check(Classify("You lost your catch due to your lack of skill.") == Miss::Lost, "got away, too skilled a fish");
    Check(Classify("Your line breaks.") == Miss::LineBroke, "line broke");
    Check(Classify("Your rod breaks.") == Miss::RodBroke, "rod broke");
    Check(Classify("\x1E\x01You didn't catch anything.\x1E\x01") == Miss::Nothing, "colour codes around the line");
    Check(Classify("  You didn't catch anything.") == Miss::Nothing, "leading spaces");
    Check(Classify("You give up and reel in your line.") == Miss::None, "giving up is not a miss");
    Check(Classify("Techlar caught a moat carp!") == Miss::None, "a catch is not a miss");
    Check(Classify("(Windy) You didn't catch anything lol") == Miss::None, "someone saying it in chat");
    Check(Classify("Windy : You didn't catch anything.") == Miss::None, "someone saying it, with the say prefix");
    Check(Classify("") == Miss::None, "an empty line");
    Check(std::string(Why(Miss::Nothing)) == "Nothing on the line" && std::string(Why(Miss::None)).empty(), "the banner's line");
    if (g_failed == 0)
        std::printf("fish result tests passed\n");
    return g_failed == 0 ? 0 : 1;
}
