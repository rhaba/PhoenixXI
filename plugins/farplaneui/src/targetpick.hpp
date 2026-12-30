#pragma once
/** Which target the target bar shows, from the game's two target entries. No game access: tools/test_targetpick.cpp.
 *
 * While a sub-target is being picked, entry 1 is the main target it was picked from and entry 0 the pick; otherwise entry 0
 * is the target. A target the entity list doesn't hold (its index is 0, past the list, or an empty slot) can still be named
 * from the entry's own entity pointer.
 */
#include <cstddef>
#include <cstdint>
#include <string>

namespace farplaneui::targetpick
{
    constexpr uint32_t kEntities = 2304;

    struct Entry
    {
        uint32_t index{0};
        bool active{false};
        bool listed{false}; // the entity list holds `index`
    };
    struct Pick
    {
        uint32_t entry{0};    // which of the two
        uint32_t index{0};    // its place in the entity list; 0: not there
        bool unlisted{false}; // targeted, but not in the entity list
    };

    // The main target when a pick is under way, unless there is none: then the pick itself.
    inline auto Choose(bool picking, const Entry& first, const Entry& second) -> Pick
    {
        const auto holds = [](const Entry& e) { return e.index != 0 && e.index < kEntities && e.listed; };
        Pick p{};
        p.entry        = picking && (second.active || holds(second)) ? 1u : 0u;
        const Entry& e = p.entry == 1u ? second : first;
        if (holds(e))
            p.index = e.index;
        else
            p.unlisted = e.active;
        return p;
    }

    // A name from the game's memory: up to its end or `size` bytes. Empty if it holds anything but plain text (not a name).
    inline auto CleanName(const char* raw, size_t size) -> std::string
    {
        std::string name;
        for (size_t i = 0; i < size && raw[i] != '\0'; ++i)
        {
            const auto c = static_cast<unsigned char>(raw[i]);
            if (c < 0x20 || c > 0x7E)
                return {};
            name += raw[i];
        }
        return name.find_first_not_of(' ') == std::string::npos ? std::string() : name;
    }
} // namespace farplaneui::targetpick
