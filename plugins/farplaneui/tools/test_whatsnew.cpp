// Tests for src/whatsnew.hpp: which notes the after-update tour shows.
#include "version.hpp"
#include "whatsnew.hpp"

#include <cstdio>
#include <cstring>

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
    using namespace farplaneui::whatsnew;
    Check(Code(3.35) == 335 && Code(3.4) == 340 && Code(0.12) == 12, "version codes");
    Check(Label(335) == "3.35" && Label(340) == "3.40" && Label(305) == "3.05", "version labels");
    Check(ParseSeen("335") == 335 && ParseSeen("") == 0 && ParseSeen("3.35") == 0 && ParseSeen("-1") == 0, "saved tour_seen");
    Check(Since(0, 335).size() == 3, "a character that never saw notes sees 3.35's");
    Check(Since(334, 335).size() == 3, "an update from 3.34 shows 3.35's");
    Check(Since(335, 335).empty(), "no notes again once seen");
    Check(Since(335, 336).size() == 2, "an update from 3.35 shows only 3.36's");
    Check(Since(334, 336).size() == 5, "skipping 3.35 shows both versions' notes");
    Check(Since(336, 337).size() == 3, "an update from 3.36 shows only 3.37's");
    Check(Since(335, 337).size() == 5, "skipping 3.36 shows both versions' notes");
    Check(Since(337, 338).size() == 1, "an update from 3.37 shows only 3.38's");
    Check(Since(336, 338).size() == 4, "skipping 3.37 shows both versions' notes");
    Check(Since(338, 339).size() == 3, "an update from 3.38 shows only 3.39's");
    Check(Since(337, 339).size() == 4, "skipping 3.38 shows both versions' notes");
    Check(Since(339, 340).size() == 2, "an update from 3.39 shows only 3.40's");
    Check(Since(338, 340).size() == 5, "skipping 3.39 shows both versions' notes");
    Check(Since(340, 341).empty(), "a version with no notes shows nothing");
    Check(Since(0, 334).empty(), "an older build does not show newer notes");
    // This build's own notes exist: a release that forgets them shows no tour.
    Check(!Since(Code(farplaneui::kPluginVersion) - 1, Code(farplaneui::kPluginVersion)).empty(), "this version has notes");
    for (const Note& n : kNotes)
        Check(n.title != nullptr && n.body != nullptr && std::strlen(n.body) < 260, "a note fits the tour card");
    if (g_failed == 0)
        std::printf("whats new tests passed\n");
    return g_failed == 0 ? 0 : 1;
}
