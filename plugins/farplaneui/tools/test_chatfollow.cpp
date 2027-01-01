// Tests for src/chatfollow.hpp: the chat log stays at its newest line when its window or its text changes size.
#include "chatfollow.hpp"

#include <cstdio>

namespace
{
    int failures = 0;
    void Check(bool ok, const char* what)
    {
        if (ok)
            return;
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", what);
    }
} // namespace

int main()
{
    using farplaneui::chatfollow::Follower;
    {
        Follower f;
        Check(f.AtBottom(500, 500, 600, 200, 1.0f), "at the bottom");
        Check(f.AtBottom(500, 560, 600, 140, 1.0f), "a shorter window keeps the newest line");
        Check(f.AtBottom(560, 560, 600, 140, 1.0f), "and goes on following");
        Check(f.AtBottom(560, 700, 480, 140, 1.0f), "a narrower window keeps it");
        Check(f.AtBottom(560, 800, 480, 140, 1.5f), "larger text keeps it");
        Check(f.AtBottom(560, 900, 480, 120, 1.5f), "several sizes in a row keep it");
        Check(!f.AtBottom(300, 900, 480, 120, 1.5f), "scrolling up stops it");
        Check(!f.AtBottom(300, 950, 480, 100, 1.5f), "a new size doesn't drag a reader back down");
        Check(f.AtBottom(947, 950, 480, 100, 1.5f), "scrolling back down starts it again");
    }
    {
        Follower f;
        Check(!f.AtBottom(100, 500, 600, 200, 1.0f), "a log first seen scrolled up is left there");
    }
    if (failures == 0)
        std::printf("chatfollow: all passed\n");
    return failures == 0 ? 0 : 1;
}
