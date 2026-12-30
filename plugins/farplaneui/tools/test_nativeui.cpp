// Tests for src/nativeui.hpp: the game's own UI stays hidden, whatever the player is doing.
#include "nativeui.hpp"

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
    namespace nu = farplaneui::nativeui;

    std::string shown;
    for (const auto& e : nu::kElements)
    {
        check(e.hidden || e.whyShown != nullptr, std::string(e.window) + " would show, and nativeui.hpp gives no reason");
        check(e.hidden || e.insteadOf == nullptr, std::string(e.window) + " would show beside " + (e.insteadOf != nullptr ? e.insteadOf : ""));
        check(!e.hidden || e.insteadOf != nullptr, std::string(e.window) + " is hidden, and nothing shows what it said");
        check(nu::HideByDefault(e.key) == e.hidden, std::string(e.key) + ": the default isn't the table's");
        if (!e.hidden)
            shown += std::string(e.window) + " ";
    }
    // Adding to this line means more of the game's own UI on the screen: ask first.
    check(shown.empty(), "none of it shows by default; shown: " + shown);
    check(nu::HideByDefault("something new"), "a part nobody listed must be hidden");

    for (const bool onTheLine : {false, true})
    {
        const auto p = nu::PartyShown(true, onTheLine, true);
        check(!p.list && !p.gauge, "the party window or its fish gauge would show beside FarplaneUI's");
    }
    check(!nu::PartyShown(true, true, false).list && nu::PartyShown(true, true, false).gauge, "fishing bar off: the game's gauge should show, without its list");
    check(!nu::StripShown(true, true), "the game's strips would show beside the panel that says the same");
    check(nu::StripShown(true, false) && nu::StripShown(false, true), "that panel off, or not asked to hide them: the strips should show");
    check(!nu::PartyShown(true, false, false).gauge, "no fish: the gauge should be hidden");
    check(nu::PartyShown(false, true, true).list && nu::PartyShown(false, false, true).gauge, "not asked to hide it: it should show");

    if (failures == 0)
        std::printf("nativeui: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
