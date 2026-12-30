// Tests for src/hiddenmenus.hpp: which game menus the chat needn't make room for, from another addon's list.
#include "hiddenmenus.hpp"

#include <cstdio>
#include <cstring>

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
    farplaneui::HiddenMenus m;
    auto send = [&m](const char* text, uint64_t now) { m.Update(text, static_cast<uint32_t>(std::strlen(text)), now); };
    Check(!m.Hides("menu    myroom", 100), "nothing said: the chat makes room as before");
    send("bank\nmyroom\nstatcom2", 1000);
    Check(m.Hides("menu    myroom", 1000) && m.Hides("menu    bank", 1500) && m.Hides("menu    statcom2", 2000), "listed menus are hidden");
    Check(!m.Hides("menu    myroo", 1000) && !m.Hides("menu    storage", 1000), "others are not");
    Check(!m.Hides("", 1000) && !m.Hides("myroom", 1000) && !m.Hides("menu    ", 1000), "no menu, or not a menu's name");
    Check(m.Hides("menu    myroom", 4000) && !m.Hides("menu    myroom", 4001), "a list that stops coming is dropped");
    send("bank", 5000);
    Check(!m.Hides("menu    myroom", 5000) && m.Hides("menu    bank", 5000), "a new list replaces the old one");
    Check(!m.HelpInPanel(5000), "a panel that leaves the game's help strip: ours shows");
    send("helpwind\nmenuwind", 5500);
    Check(m.HelpInPanel(5500) && !m.HelpInPanel(8501), "a panel with its own help, for as long as it says so");
    send("\n", 6000);
    Check(!m.Hides("menu    bank", 6000), "an empty list: nothing hidden");
    send("waytoolongname\n\nauc1\n", 7000);
    Check(m.Hides("menu    auc1", 7000) && !m.Hides("menu    waytoolongname", 7000), "a name too long is left out");
    const std::string big(farplaneui::HiddenMenus::kMaxBytes + 1, 'a');
    m.Update(big.data(), static_cast<uint32_t>(big.size()), 7100);
    m.Update(nullptr, 5, 7100);
    Check(m.Hides("menu    auc1", 7100), "too large, or no bytes: ignored");
    m.Update(nullptr, 0, 7200);
    Check(!m.Hides("menu    auc1", 7200), "no data at all: an empty list");
    return failures == 0 ? 0 : 1;
}
