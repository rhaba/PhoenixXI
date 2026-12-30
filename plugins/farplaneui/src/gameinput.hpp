#pragma once

// The game input bar, opened by the game while the input line is usable (a search result's "send tell",
// another menu that writes "/tell Name " into it), is redirected to the input line: its text is taken, the
// bar is closed with Escape (nothing in the SDK closes it), and the input line opens with that text.
//
// The Escape has to reach the game, so it is sent before the input line opens (an open input line keeps the whole
// keyboard from the game). If the bar does not close, it is left open with its text put back.
//
// No Ashita and no Windows headers: tools/test_gameinput.cpp runs it headless; mod_chat.cpp feeds it the bar's
// state and does what it returns.

#include <cstdint>
#include <string>
#include <string_view>

namespace farplaneui::gameinput
{
    constexpr uint8_t kDikEscape     = 0x01;
    constexpr uint64_t kHoldMs       = 50;  // Escape's press to its release
    constexpr uint64_t kCloseWaitMs  = 250; // after the release, how long the bar gets to close
    constexpr int kMaxEscapes        = 2;   // then it is left to the player
    constexpr uint64_t kChatKeyMs    = 500; // a bar that opens this soon after a chat key was opened by it

    enum class Key
    {
        None,
        EscapeDown,
        EscapeUp,
    };

    // True when the game input bar is the macro editor's: a macro's name or one of its lines, a macro book's name, an
    // equipment set's. Its text is never chat, though a macro line starts with a slash too. menu: the game menu the bar
    // was opened from ("menu    macro"). The macro bars held up with Ctrl or Alt ("mcr1long", "mcr2pall") aren't it.
    inline auto IsMacroField(std::string_view menu) -> bool
    {
        constexpr std::string_view kMenu = "menu    ";
        if (menu.substr(0, kMenu.size()) != kMenu)
            return false;
        menu.remove_prefix(kMenu.size());
        if (menu == "macro")
            return true;
        return menu.size() > 3 && menu.substr(0, 3) == "mcr" && menu[3] != '1' && menu[3] != '2';
    }

    // True when the game input bar was opened for a menu's own text field (the delivery box's recipient, a search
    // comment, anything in the macro editor), not for chat. menuBefore: the game menu up the frame before the bar
    // opened, empty when none. barText: the bar's text as it opened. A menu that fills in a chat command ("/tell Name "
    // from a search result) opened it for chat, and so did a chat key pressed over a menu (OpenedByChatKey). Ask once,
    // as the bar opens: what is typed later doesn't change whose it is.
    inline auto IsMenuField(std::string_view menuBefore, std::string_view barText, bool byChatKey) -> bool
    {
        if (IsMacroField(menuBefore))
            return true;
        return !menuBefore.empty() && !byChatKey && (barText.empty() || barText[0] != '/');
    }

    // True when a key that opens chat (Space, /) opened the bar. Over a menu with no text field, such as the craft
    // result, the game opens its chat bar for Space. Menu text fields are opened with Enter or a click.
    // lastKeyIsChat: the last key pressed is one of those keys. pressedAt: when, 0 for never.
    inline auto OpenedByChatKey(bool lastKeyIsChat, uint64_t pressedAt, uint64_t now) -> bool
    {
        return lastKeyIsChat && pressedAt != 0 && now - pressedAt <= kChatKeyMs;
    }

    // What the caller does this frame, in this order: empty the game input bar, send the key, put text back in the
    // game input bar, open the input line with text.
    struct Action
    {
        bool clearGameBar{false};
        Key key{Key::None};
        bool restoreGameBar{false};
        bool openLine{false};
        std::string text;
    };

    class Redirect
    {
    public:
        // One frame. barOpen: the game input bar is open. lineUsable: the input line could take it (shown,
        // enabled, not already open). barText: the bar's text as plain text. enterHeld: Enter is down; the line
        // waits for it to come up, so the Enter that chose "send tell" can't send the half-written line.
        auto Step(uint64_t now, bool barOpen, bool lineUsable, const std::string& barText, bool enterHeld = false) -> Action
        {
            Action a;
            const bool opened = barOpen && !wasOpen_;
            wasOpen_          = barOpen;
            switch (phase_)
            {
            case Phase::Idle:
                if (!opened || !lineUsable)
                    break;
                text_    = barText;
                escapes_ = 1;
                phase_ = Phase::EscapeHeld, at_ = now;
                a.clearGameBar = true; // so the Escape only closes it
                a.key          = Key::EscapeDown;
                break;
            case Phase::EscapeHeld:
                if (now - at_ < kHoldMs)
                    break;
                phase_ = Phase::Waiting, at_ = now;
                a.key = Key::EscapeUp;
                break;
            case Phase::Waiting:
                if (!barOpen && enterHeld)
                    break;
                if (!barOpen)
                {
                    phase_      = Phase::Idle;
                    a.openLine = true;
                    a.text     = text_;
                    break;
                }
                if (now - at_ < kCloseWaitMs)
                    break;
                if (escapes_ < kMaxEscapes)
                {
                    ++escapes_;
                    phase_ = Phase::EscapeHeld, at_ = now;
                    a.key = Key::EscapeDown;
                    break;
                }
                phase_            = Phase::Idle; // the bar stayed: leave it as the game opened it
                a.restoreGameBar = true;
                a.text           = text_;
                break;
            }
            return a;
        }
        auto Busy(void) const -> bool { return phase_ != Phase::Idle; }

    private:
        enum class Phase
        {
            Idle,
            EscapeHeld,
            Waiting,
        };
        Phase phase_{Phase::Idle};
        uint64_t at_{0};
        int escapes_{0};
        bool wasOpen_{false};
        std::string text_;
    };
}
