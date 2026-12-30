// Side-rail tab edges and the old saved side (src/railsides.hpp).
#include "railsides.hpp"

#include <cstdio>

using namespace farplaneui::ember::rail::sides;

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
    Check(!KeepOldSide("loot", "left") && !KeepOldSide("dps", "left"), "Treasure Pool and DPS on the old default left move right");
    Check(KeepOldSide("loot", "right") && KeepOldSide("dps", "right"), "a Treasure Pool or DPS tab the player put right stays");
    Check(KeepOldSide("tracker", "left") && KeepOldSide("quests", "left") && KeepOldSide("craft", "left"),
        "a tab the player moved to the left stays there");
    Check(KeepOldSide("tracker", "right"), "a tab on its old default right stays right");
    Check(ClampTop(-30.0f, 1000.0f, 56.0f) == 8.0f, "the grip can't push the tabs off the top");
    Check(ClampTop(990.0f, 1000.0f, 56.0f) == 944.0f, "the grip leaves room for a tab above the dock");
    Check(ClampTop(300.0f, 1000.0f, 56.0f) == 300.0f, "a top in range is kept");
    Check(ClampTop(300.0f, 20.0f, 56.0f) == 8.0f, "no room at all: the top stays at its least");
    Check(ClampPin({500, 300}, 368, 1920, 1080).x == 500 && ClampPin({500, 300}, 368, 1920, 1080).y == 300,
        "a pinned panel dropped on screen stays where it was dropped");
    Check(ClampPin({1900, 1070}, 368, 1920, 1080).x == 1872 && ClampPin({1900, 1070}, 368, 1920, 1080).y == 1032,
        "dropped off the bottom right: 48 px stays on screen");
    Check(ClampPin({-1000, -50}, 368, 1920, 1080).x == 48 - 368 && ClampPin({-1000, -50}, 368, 1920, 1080).y == 0,
        "dropped off the top left: 48 px stays on screen");
    const Box tab{2528, 226, 2560, 311};
    Check(Overlaps(tab, {2432, 48, 2544, 298}), "a game menu reaching under a tab overlaps it");
    Check(!Overlaps(tab, {2432, 48, 2528, 298}), "a menu that ends where the tab starts doesn't");
    Check(!Overlaps(tab, {2432, 48, 2544, 226}), "nor one that ends just above it");
    Check(TabMakesWay(true, false, false) && !TabMakesWay(false, false, false), "only a tab over a menu makes way");
    Check(!TabMakesWay(true, true, false), "an open panel keeps its tab, to close it by");
    Check(!TabMakesWay(true, false, true), "every tab stays while they are being moved");
    std::printf("railsides: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
