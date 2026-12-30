// FarplaneUI - the game menus another addon draws itself and keeps out of sight (pure, tested headless by
// tools/test_hiddenmenus.cpp).
//
// Tsunagi's themed menus hide the game's own window and draw a panel in its place. The game still has the window open, so
// the chat would make room for something nobody can see. The addon raises kEvent (IPluginManager::RaiseEvent) with the
// names of the windows it hides, one a line, when they change and about once a second. A list that stops coming is
// dropped after kKeepMs, so the chat makes room again if the addon goes away without saying so.
#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <string_view>

namespace farplaneui
{
    class HiddenMenus
    {
    public:
        static constexpr const char* kEvent     = "farplaneui_hidden_menus";
        static constexpr uint64_t kKeepMs       = 3000;
        static constexpr uint32_t kMaxBytes     = 4096;
        static constexpr size_t kMaxName        = 8; // a window's name is 8 characters after "menu    "
        static constexpr std::string_view kMenu = "menu    ";

        // The event's bytes (untrusted: anything can raise it). A list too large is ignored.
        void Update(const void* data, uint32_t size, uint64_t now)
        {
            if (size > kMaxBytes || (data == nullptr && size != 0))
                return;
            names_.clear();
            at_ = now;
            std::string_view rest(static_cast<const char*>(data), size);
            while (!rest.empty())
            {
                const size_t end            = rest.find('\n');
                const std::string_view name = rest.substr(0, end);
                if (!name.empty() && name.size() <= kMaxName)
                    names_.emplace(name);
                if (end == std::string_view::npos)
                    break;
                rest.remove_prefix(end + 1);
            }
        }
        // menu: a window's name as mod::TopMenuName gives it ("menu    myroom").
        [[nodiscard]] auto Hides(std::string_view menu, uint64_t now) const -> bool
        {
            if (names_.empty() || now - at_ > kKeepMs || menu.substr(0, kMenu.size()) != kMenu)
                return false;
            return names_.count(std::string(menu.substr(kMenu.size()))) != 0;
        }

        // Whether the menu in use shows its title and help itself, in the addon's panel: it hides the game's help strip then.
        [[nodiscard]] auto HelpInPanel(uint64_t now) const -> bool { return Hides("menu    helpwind", now); }

    private:
        std::set<std::string> names_;
        uint64_t at_{0};
    };
} // namespace farplaneui
