// Headless checks for src/gameinput.hpp: the game input bar redirected to the input line.
#include "gameinput.hpp"
#include <cstdio>
#include <cstdlib>

using namespace farplaneui::gameinput;

static int failures = 0;
static void Check(bool ok, const char* expected)
{
    if (!ok)
    {
        std::fprintf(stderr, "FAIL: expected %s\n", expected);
        ++failures;
    }
}

int main()
{
    {
        // The macro editor's text fields, and the menus that aren't it.
        for (const char* m : {"menu    macro", "menu    mcrledit", "menu    mcrbedit", "menu    mcrselop", "menu    mcresmn"})
            Check(IsMacroField(m), m);
        for (const char* m : {"", "macro", "menu    ", "menu    mcr", "menu    mcr1long", "menu    mcr2pall", "menu    scresult", "menu    cmdmenu"})
            Check(!IsMacroField(m), "a menu that isn't the macro editor");
    }
    {
        // A search result's "send tell": the bar opens with "/tell Name ", closes on the first Escape.
        Redirect h;
        Check(!h.Step(0, false, true, "").openLine, "nothing while the bar is closed");
        Action a = h.Step(10, true, true, "/tell Alice ");
        Check(a.clearGameBar && a.key == Key::EscapeDown, "the bar emptied and Escape pressed as it opens");
        Check(h.Busy(), "the redirect to be under way");
        Check(h.Step(30, true, true, "").key == Key::None, "Escape held for kHoldMs");
        Check(h.Step(60, true, true, "").key == Key::EscapeUp, "Escape released");
        a = h.Step(80, false, true, "");
        Check(a.openLine && a.text == "/tell Alice ", "the input line opened with the tell once the bar closed");
        Check(!h.Busy(), "the redirect to be over");
        Check(!h.Step(90, false, true, "").openLine, "the line opened only once");
    }
    {
        // The bar opens while the input line can't take it: left alone.
        Redirect h;
        Check(h.Step(0, true, false, "/tell Alice ").key == Key::None && !h.Busy(), "the bar left alone when the line isn't usable");
        Check(h.Step(10, true, true, "/tell Alice ").key == Key::None, "no redirect later for a bar that was already open");
    }
    {
        // The bar won't close: a second Escape, then it is left open with its text put back.
        Redirect h;
        h.Step(0, true, true, "/tell Bob ");
        h.Step(50, true, true, "");
        Check(h.Step(100, true, true, "").key == Key::None, "the bar given kCloseWaitMs to close");
        Check(h.Step(300, true, true, "").key == Key::EscapeDown, "a second Escape after the wait");
        h.Step(350, true, true, "");
        const Action a = h.Step(600, true, true, "");
        Check(!a.openLine && a.restoreGameBar && a.text == "/tell Bob ", "after kMaxEscapes, the bar kept with its text put back");
        Check(!h.Busy(), "the redirect over after giving up");
    }
    {
        // The Enter that chose "send tell" is still down when the bar closes: the line waits for it.
        Redirect h;
        h.Step(0, true, true, "/tell Carol ");
        h.Step(50, true, true, "");
        Check(!h.Step(60, false, true, "", true).openLine, "the line kept shut while Enter is held");
        Check(h.Step(90, false, true, "", false).openLine, "the line opened once Enter is up");
    }
    {
        // A second opening after the first redirect is redirected too.
        Redirect h;
        h.Step(0, true, true, "/tell A ");
        h.Step(50, true, true, "");
        h.Step(60, false, true, "");
        h.Step(70, false, true, "");
        Check(h.Step(80, true, true, "/tell B ").key == Key::EscapeDown, "the next opening redirected too");
    }
    {
        // Whose the bar is: a game menu's own text field, or chat.
        Check(IsMenuField("menu    delivery", "", false), "an empty field opened from a menu to be the menu's");
        Check(IsMenuField("menu    delivery", "Retainer", false), "a filled-in recipient to be the menu's");
        Check(!IsMenuField("menu    cmdmenu", "/tell Alice ", false), "a tell a menu started to be chat");
        Check(!IsMenuField("", "", false), "an empty bar opened with no menu up to be chat");
        Check(!IsMenuField("", "hello", false), "a bar with text opened with no menu up to be chat");
        Check(!IsMenuField("menu    cmdmenu", "", true), "Space over a menu (the craft result) to be chat");
        Check(IsMenuField("menu    macro", "/ma \"Cure\" <t>", false), "a macro line to be the macro editor's, slash and all");
        Check(IsMenuField("menu    macro", "", true), "the macro editor's to stay its own after a Space");
    }
    {
        // Which key opened the bar.
        Check(OpenedByChatKey(true, 1000, 1016), "a bar opening a frame after Space to be opened by it");
        Check(!OpenedByChatKey(false, 1000, 1016), "a bar opening after Enter not to be opened by a chat key");
        Check(!OpenedByChatKey(true, 1000, 1001 + kChatKeyMs), "a Space pressed long before not to count");
        Check(!OpenedByChatKey(true, 0, 10), "no key pressed yet not to count");
    }
    if (failures != 0)
    {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    std::printf("gameinput: all checks passed\n");
    return EXIT_SUCCESS;
}
