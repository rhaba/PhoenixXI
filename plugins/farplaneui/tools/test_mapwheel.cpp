// The minimap's Ctrl + wheel notches (src/mapwheel.hpp).
#include "mapwheel.hpp"

#include <cstdio>
#include <cstdlib>

using namespace farplaneui::mapwheel;

namespace
{
    int checks = 0, failures = 0;
    void Check(bool ok, const char* what)
    {
        ++checks;
        if (!ok)
        {
            ++failures;
            std::printf("FAIL: %s\n", what);
        }
    }
}

int main(void)
{
    Check(Notches(0.0f, 1.0f, 60000) == 1.0f, "Tsunagi: a turn only the GUI hears zooms in");
    Check(Notches(0.0f, -2.0f, 60000) == -2.0f, "Tsunagi: a turn only the GUI hears zooms out");
    Check(Notches(1.0f, 0.0f, 0) == 1.0f, "Ashita: a turn only the hook hears zooms");
    Check(Notches(1.0f, 1.0f, 0) == 1.0f, "a turn both hear in one frame counts once");
    Check(Notches(0.0f, 1.0f, 16) == 0.0f, "the GUI's copy a frame after the hook's isn't counted again");
    Check(Notches(0.0f, 1.0f, kSameNotchMs) == 1.0f, "a GUI turn long after the hook's is a new one");
    Check(Notches(0.0f, 0.0f, 60000) == 0.0f, "no turn, no zoom");
    std::printf("mapwheel: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
