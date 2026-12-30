// Tests for src/panelswitch.hpp: the Panels page's list.
#include "panelswitch.hpp"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

namespace
{
    int g_failed = 0;
    void Check(bool ok, const std::string& what)
    {
        if (!ok)
        {
            std::printf("FAIL: %s\n", what.c_str());
            ++g_failed;
        }
    }
} // namespace

auto main() -> int
{
    using namespace farplaneui::panelswitch;
    std::set<std::string> modules, edits;
    for (const Switch& s : kSwitches)
    {
        Check(modules.insert(s.module).second, std::string("one switch per module: ") + s.module);
        if (*s.editId != '\0')
            Check(edits.insert(s.editId).second, std::string("one switch per edit panel: ") + s.editId);
        Check(*s.label != '\0' && *s.about != '\0', std::string("a label and a line: ") + s.module);
    }
    // A module without a ShownFlag has no switch: the page and /fpui edit leave it out without a word.
    std::ifstream in(SOURCE_DIR "/modules.hpp", std::ios::binary);
    const std::string source((std::istreambuf_iterator<char>(in)), {});
    Check(!source.empty(), "src/modules.hpp can be read");
    for (const Switch& s : kSwitches)
    {
        const size_t name = source.find("Name(void) const -> const char* override { return \"" + std::string(s.module) + "\"; }");
        const size_t end  = source.find("\n    class ", name);
        Check(name != std::string::npos && source.substr(name, end - name).find("ShownFlag(void)") != std::string::npos,
            std::string("listed, but its module gives no ShownFlag, so its switch is missing: ") + s.module);
    }
    // The Panels layout's five, which the request was for: each has its eye in /fpui edit.
    for (const char* id : {"chat", "minimap", "dock_dmg", "party", "gear"})
        Check(ForEditPanel(id) != nullptr, std::string("the dock panel has a switch: ") + id);
    Check(std::string(ForEditPanel("gear")->module) == "equip", "the gear grid is the equipment module");
    Check(ForEditPanel("") == nullptr && ForEditPanel("alerts") == nullptr, "a panel without a switch has no eye");
    if (g_failed == 0)
        std::printf("panel switch tests passed\n");
    return g_failed == 0 ? 0 : 1;
}
