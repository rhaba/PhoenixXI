// Tests for src/docklayout.hpp (the dock layout table). Checks rather than assert, so a Release build (NDEBUG) tests too.
#include "docklayout.hpp"

#include <cstdio>
#include <string>

namespace
{
    int failures = 0;
    void Check(bool ok, const std::string& what)
    {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    }
} // namespace

int main()
{
    using namespace farplaneui::ember;

    // Saved settings depend on these exact strings.
    Check(std::string(DockLayoutName(DockLayout::Ember)) == "ember", "Ember's ini name is 'ember'");
    Check(std::string(DockLayoutName(DockLayout::Modern)) == "modern", "Modern's ini name is 'modern'");
    Check(std::string(DockLayoutName(DockLayout::Panels)) == "panels", "Panels' ini name is 'panels'");
    for (int t = 0; t < kDockThemes; ++t)
    {
        DockLayout layout{};
        Check(!ParseDockLayout(DockThemeName(static_cast<DockTheme>(t)), layout) || layout != DockLayout::Panels, "no theme's name chooses Panels");
        Check(LayoutOfTheme(static_cast<DockTheme>(t)) != DockLayout::Panels, "no theme starts in Panels: it is only ever chosen");
    }

    // Up to 3.34 the theme chose the layout and no layout was saved. Each saved theme keeps the layout it had.
    const struct
    {
        const char* theme;
        DockLayout layout;
    } before[] = {{"ember", DockLayout::Ember}, {"modern", DockLayout::Modern}, {"metalworks", DockLayout::Ember}, {"whitegate", DockLayout::Modern}};
    for (const auto& b : before)
    {
        DockTheme theme{};
        Check(ParseDockTheme(b.theme, theme), std::string("'") + b.theme + "' is still a saved theme name");
        for (const char* saved : {"", "on", "embers", " modern"})
            Check(SavedDockLayout(saved, theme) == b.layout, std::string(b.theme) + " with the saved layout '" + saved + "' keeps its layout from 3.34");
    }

    // A saved layout wins over the theme's, whatever the theme.
    for (int t = 0; t < kDockThemes; ++t)
        for (int i = 0; i < kDockLayouts; ++i)
        {
            const auto layout = static_cast<DockLayout>(i);
            const auto theme  = static_cast<DockTheme>(t);
            Check(SavedDockLayout(DockLayoutName(layout), theme) == layout, std::string("a saved '") + DockLayoutName(layout) + "' layout wins in " + DockThemeName(theme));
        }

    // /fpui theme sets the layout too when its argument is a layout's name: "ember" and "modern", as up to 3.34, and no other.
    for (int t = 0; t < kDockThemes; ++t)
    {
        const auto theme = static_cast<DockTheme>(t);
        DockLayout layout{};
        const bool both = ParseDockLayout(DockThemeName(theme), layout);
        Check(both == (theme == DockTheme::Ember || theme == DockTheme::Modern), std::string("whether '") + DockThemeName(theme) + "' names a layout too");
        Check(!both || layout == LayoutOfTheme(theme), std::string("'") + DockThemeName(theme) + "' sets the layout it had in 3.34");
        Check(!ParseDockLayout(DockThemeLabel(theme), layout), std::string("'") + DockThemeLabel(theme) + "' names only a look");
    }

    DockLayout out = DockLayout::Modern;
    Check(ParseDockLayout("EMBER", out) && out == DockLayout::Ember, "case does not matter");
    out = DockLayout::Modern;
    Check(!ParseDockLayout("metalworks", out) && out == DockLayout::Modern, "a theme's name is no layout, and changes nothing");

    Check(DrawsBandLine(true, false), "the classic band keeps its accent line");
    Check(!DrawsBandLine(true, true), "no accent line behind the dock, where it showed in the gaps");
    Check(!DrawsBandLine(false, false), "off stays off");

    if (failures == 0)
        std::puts("dock layout table tests passed");
    return failures == 0 ? 0 : 1;
}
