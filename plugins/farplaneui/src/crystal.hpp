// FarplaneUI - using a crystal from the Items window (pure, tested headless by tools/test_crystal.cpp).
//
// A crystal isn't used with /item: the server only answers with an error. The game's own item list opens the synthesis
// window for it, and nothing is sent until the player confirms there. So a crystal opens that list with the game's own
// Ctrl+I, which our key bind has to let through, and kEvent tells Tsunagi's themed menus which crystal to pick in it.
// Without those menus the list is open and the player picks the crystal.
#pragma once

#include <cstdint>
#include <string_view>

namespace farplaneui::crystal
{
    // IPluginManager::RaiseEvent, the item id as 4 bytes, low byte first.
    constexpr const char* kEvent = "farplaneui_craft";

    // The eight elemental crystals, and their HQ kinds (Inferno Crystal and so on).
    constexpr auto Is(uint32_t itemId) -> bool { return (itemId >= 4096 && itemId <= 4103) || (itemId >= 4238 && itemId <= 4245); }

    enum class Open
    {
        Press,  // no game menu is up: press Ctrl+I
        Already, // a menu the item list is reached from, or the list itself
        Busy,   // another game menu: the shortcut does nothing there
    };
    // menu: the open game menu's name as mod::TopMenuName gives it ("" when there's none).
    constexpr auto HowToOpen(std::string_view menu) -> Open
    {
        if (menu.empty())
            return Open::Press;
        return menu == "menu    inventor" || menu == "menu    menuwind" ? Open::Already : Open::Busy;
    }

    constexpr uint64_t kHoldMs = 60; // each step lasts at least this long, so the game reads it

    enum class Key
    {
        None,
        CtrlDown,
        LetterDown,
        LetterUp,
        CtrlUp,
        BothUp, // given up half way: never leave a key down
    };

    // Ctrl+I, one key event a step. Active() from Start until the game has read the last release.
    class Keys
    {
        enum class Step
        {
            Idle,
            Ctrl,
            CtrlHeld,
            LetterHeld,
            LetterOff,
            Settle,
        };
        Step step_{Step::Idle};
        uint64_t at_{0};

        auto Go(Step next, uint64_t now, Key key) -> Key
        {
            step_ = next;
            at_   = now;
            return key;
        }

    public:
        [[nodiscard]] auto Active(void) const -> bool { return step_ != Step::Idle; }
        void Start(uint64_t now) { step_ = Step::Ctrl, at_ = now; }
        auto Stop(void) -> Key
        {
            const bool held = step_ == Step::CtrlHeld || step_ == Step::LetterHeld || step_ == Step::LetterOff;
            step_           = Step::Idle;
            return held ? Key::BothUp : Key::None;
        }
        // One frame. focused: the game window has the keyboard.
        auto Next(uint64_t now, bool focused) -> Key
        {
            if (step_ == Step::Idle)
                return Key::None;
            if (!focused)
                return Stop();
            if (now - at_ < kHoldMs)
                return Key::None;
            switch (step_)
            {
            case Step::Ctrl: return Go(Step::CtrlHeld, now, Key::CtrlDown);
            case Step::CtrlHeld: return Go(Step::LetterHeld, now, Key::LetterDown);
            case Step::LetterHeld: return Go(Step::LetterOff, now, Key::LetterUp);
            case Step::LetterOff: return Go(Step::Settle, now, Key::CtrlUp);
            case Step::Settle:
            case Step::Idle: break;
            }
            return Go(Step::Idle, now, Key::None);
        }
    };
} // namespace farplaneui::crystal
