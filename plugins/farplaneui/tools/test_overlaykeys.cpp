// Headless test for src/usability/overlaykeys.hpp: what can't be seen takes no keys and no clicks.
#include "usability/overlaykeys.hpp"

#include <cstdio>

namespace
{
    int failures = 0;

    void Check(const char* what, bool ok)
    {
        std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
        failures += ok ? 0 : 1;
    }

    struct Point
    {
        float x, y;
    };
    struct Input // the part of usab::Input the mouse is in
    {
        Point mouse{400.0f, 300.0f};
        bool mouseDown{true}, mouseClicked{true}, mouseReleased{true};
        float wheel{1.0f};
        bool shift{true};
    };
} // namespace

int main()
{
    using namespace farplaneui::ember::usab;
    Check("the tour card is up: its keys", TakesKeys(true, false, true));
    Check("nothing open: the game's keys", !TakesKeys(true, false, false));
    Check("typing in the chat: not taken", !TakesKeys(true, true, true));
    Check("open but not drawn (title screen, cutscene): the game's keys", !TakesKeys(false, false, true));

    Input in;
    DropMouse(in);
    Check("no click", !in.mouseDown && !in.mouseClicked && !in.mouseReleased);
    Check("nowhere on the screen", in.mouse.x < 0.0f && in.mouse.y < 0.0f);
    Check("no wheel", in.wheel == 0.0f);
    Check("the rest is as it was", in.shift);
    std::printf("%s\n", failures == 0 ? "all passed" : "failed");
    return failures == 0 ? 0 : 1;
}
