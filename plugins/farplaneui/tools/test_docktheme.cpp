// Tests for src/docktheme.hpp (the dock theme table) and src/theme_colours.hpp. Checks rather than assert, so a Release build (NDEBUG) tests too.
#include "daytheme.hpp"
#include "docktheme.hpp"
#include "theme_colours.hpp"

#include <cstdio>
#include <string>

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
    using namespace farplaneui::ember;

    // Every theme's Timers / cast bar fill is one the bar art has.
    for (const DockThemeInfo& info : kDockThemeInfo)
        Check(IsBarFill(info.barFill), "each theme's bar fill has art");
    Check(std::string(DockThemeBarFill(DockTheme::Ember)) == "ember" && std::string(DockThemeBarFill(DockTheme::Modern)) == "misty" &&
              std::string(DockThemeBarFill(DockTheme::Metalworks)) == "hatch" && std::string(DockThemeBarFill(DockTheme::Whitegate)) == "gilded",
        "the theme bar fills: Brass ember, Crystal misty, Metalworks hatch, Whitegate gilded");

    // Saved settings and the art folders depend on these exact strings.
    Check(std::string(DockThemeName(DockTheme::Ember)) == "ember", "Ember's ini name");
    Check(std::string(DockThemeName(DockTheme::Modern)) == "modern", "Modern's ini name");
    Check(std::string(DockThemeFolder(DockTheme::Ember)).empty(), "Ember has no redirect folder");
    Check(std::string(DockThemeFolder(DockTheme::Modern)) == "modern_dock\\", "Modern's art folder");
    Check(std::string(DockThemeLabel(DockTheme::Ember)) == "Brass", "players read Ember's look as Brass");
    Check(std::string(DockThemeLabel(DockTheme::Modern)) == "Crystal", "players read Modern's look as Crystal");
    Check(std::string(DockThemeName(DockTheme::Metalworks)) == "metalworks", "Metalworks' ini name");
    Check(std::string(DockThemeFolder(DockTheme::Metalworks)) == "metalworks_dock\\", "Metalworks' art folder");
    Check(std::string(DockThemeName(DockTheme::Whitegate)) == "whitegate", "Whitegate's ini name");
    Check(std::string(DockThemeFolder(DockTheme::Whitegate)) == "whitegate_dock\\", "Whitegate's art folder");
    DockTheme winter = DockTheme::Ember;
    Check(ParseDockTheme("winter", winter) && winter == DockTheme::Winter && ParseDockTheme("Phoenix Winter", winter),
        "Phoenix Winter by its ini name and its label");
    Check(std::string(DockThemeFolder(DockTheme::Winter)) == "winter_dock\\" && std::string(DockThemeBarFill(DockTheme::Winter)) == "misty",
        "Phoenix Winter's art folder and its ice-blue bar");
    Check(ThemeColour(DockTheme::Winter, 0xcf733e80) == 0x5cbde980, "the accent becomes ice blue");

    Check(std::string(DockThemeName(DockTheme::FlowerField)) == "flowerfield" && std::string(DockThemeName(DockTheme::MoonlitLake)) == "moonlitlake",
        "the Farplane themes' ini names");
    Check(std::string(DockThemeFolder(DockTheme::FlowerField)) == "flowerfield_dock\\" && std::string(DockThemeFolder(DockTheme::MoonlitLake)) == "moonlitlake_dock\\",
        "the Farplane themes' art folders");
    Check(ThemeColour(DockTheme::FlowerField, 0xcf733e80) == 0xffa04080 && ThemeColour(DockTheme::MoonlitLake, 0xcf733e80) == 0x7fd6d080,
        "the accent becomes orange by day and teal by night");

    // From 6:00 to 18:00 of Vana'diel's day it is Flower field, and Moonlit lake the rest, whichever theme was picked.
    for (int i = 0; i < kDockThemes; ++i)
    {
        const auto picked = static_cast<DockTheme>(i);
        for (const double day : {6.0, 12.0, 17.99})
            Check(ThemeAtHour(picked, day) == DockTheme::FlowerField, "Flower field by day");
        for (const double night : {0.0, 5.99, 18.0, 23.99})
            Check(ThemeAtHour(picked, night) == DockTheme::MoonlitLake, "Moonlit lake by night");
    }

    // Colours written for Ember: glass, metal and accent change, the alpha is kept, a colour with a meaning is left alone.
    constexpr DockTheme kMetal = DockTheme::Metalworks;
    Check(ThemeColour(kMetal, 0xcf733e80) == 0xa8402b80, "the accent becomes oxide, its alpha kept");
    Check(ThemeColour(kMetal, 0x0a0c1800) == 0x14161700, "alpha 0 stays 0");
    Check(ThemeColour(DockTheme::Ember, 0xcf733e80) == 0xcf733e80 && ThemeColour(DockTheme::Modern, 0xcf733e80) == 0xcf733e80,
        "Ember and Modern draw colours as written");
    Check(ThemeColour(DockTheme::Whitegate, 0xcf733e80) == 0xe9a52b80, "the accent becomes saffron");
    for (int i = 0; i < kDockThemes; ++i)
    {
        const auto theme = static_cast<DockTheme>(i);
        Check(ThemeColour(theme, 0xe5533aff) == 0xe5533aff && ThemeColour(theme, 0x7cc9a0ff) == 0x7cc9a0ff, "danger and success are kept");
        const auto pairs = ThemeColours(theme);
        for (size_t a = 0; a < pairs.size(); ++a)
        {
            const uint32_t once = ThemeColour(theme, pairs[a].from << 8 | 0xff);
            Check(once == (pairs[a].to << 8 | 0xff), "every listed colour is reached: none is listed twice");
            Check(ThemeColour(theme, once) == once, "recolouring twice changes nothing more");
        }
    }

    for (int i = 0; i < kDockThemes; ++i)
    {
        const auto theme = static_cast<DockTheme>(i);
        const std::string name = DockThemeName(theme);
        // Start from another theme, so a parse that writes nothing is caught.
        DockTheme out = static_cast<DockTheme>((i + 1) % kDockThemes);
        Check(ParseDockTheme(name, out) && out == theme, "a theme's name parses back to it");
        out = static_cast<DockTheme>((i + 1) % kDockThemes);
        Check(ParseDockTheme(DockThemeLabel(theme), out) && out == theme, "a theme's label parses back to it");
        for (const char c : name)
            Check(c >= 'a' && c <= 'z', "an ini name is lower-case letters");
        const std::string folder = DockThemeFolder(theme);
        Check(folder.empty() || folder.back() == '\\', "an art folder ends in a backslash");
        for (int j = 0; j < i; ++j)
        {
            const auto other = static_cast<DockTheme>(j);
            Check(name != DockThemeName(other) && !SameThemeName(name, DockThemeLabel(other)) && !SameThemeName(DockThemeLabel(theme), DockThemeName(other)) &&
                      !SameThemeName(DockThemeLabel(theme), DockThemeLabel(other)),
                "no name or label is another theme's");
        }
    }

    // Not a dock theme: refused, and the current choice is kept. "on" and "height" are /fpui theme's other arguments.
    // Parchment and Nightfall were in test builds of 3.40 only: settings saved with one keep the default, Brass.
    for (const char* bad : {"", "on", "off", "height", "emb", "embers", " ember", "farplane9", kByHourName, "parchment", "nightfall"})
    {
        DockTheme out = DockTheme::Modern;
        Check(!ParseDockTheme(bad, out) && out == DockTheme::Modern, "an unknown name is refused and changes nothing");
    }

    if (failures == 0)
        std::puts("dock theme table tests passed");
    return failures == 0 ? 0 : 1;
}
