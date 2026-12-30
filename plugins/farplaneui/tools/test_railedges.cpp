// Headless test for src/railedges.hpp: when the tabs' widths are sent, and their bytes.
#include "railedges.hpp"

#include <cstdio>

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
    using farplaneui::RailEdges;
    RailEdges e;
    Check(e.Next(0, 31, 0), "the first is sent, even at time 0");
    Check(e.Data() == RailEdges::Bytes{0, 0, 31, 0}, "left, then right");
    Check(!e.Next(0, 31, 999), "the same again within a second: not sent");
    Check(e.Next(0, 31, 1000), "and once a second");
    Check(e.Next(300, 31, 1001) && e.Data() == RailEdges::Bytes{44, 1, 31, 0}, "a change is sent at once, low byte first");
    Check(e.Next(0, 0, 1002) && e.Data() == RailEdges::Bytes{}, "no tabs: nothing to leave free");
    Check(e.Next(-5, 1e9f, 1003) && e.Data() == RailEdges::Bytes{0, 0, 255, 255}, "never outside its two bytes");
    if (failures == 0)
        std::printf("railedges: ok\n");
    return failures == 0 ? 0 : 1;
}
