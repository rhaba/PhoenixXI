#include "gamecode.hpp"

#include "patternsearch.hpp"

#include <chrono>
#include <cstdio>

namespace farplaneui::gamecode
{
    namespace
    {
        patternsearch::Finder g_finder;
        double g_searchMs = 0.0;

        template <typename Fn>
        auto Search(Fn&& look) -> uintptr_t
        {
            const Image game = Game();
            if (!game)
                return 0;
            const auto start = std::chrono::steady_clock::now();
            g_finder.Range(game.base, game.size);
            const uintptr_t at = look();
            g_searchMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            return at;
        }
    } // namespace

    auto Game(void) -> Image
    {
        const HMODULE m = ::GetModuleHandleA("FFXiMain.dll");
        if (m == nullptr)
            return {};
        const auto base = reinterpret_cast<uintptr_t>(m);
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE)
            return {};
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + static_cast<uintptr_t>(dos->e_lfanew));
        if (nt->Signature != IMAGE_NT_SIGNATURE)
            return {};
        return {base, nt->OptionalHeader.SizeOfImage};
    }

    auto Find(std::string_view pattern, size_t nth) -> uintptr_t
    {
        return Search([&] { return g_finder.Find(pattern, nth); });
    }
    auto FindOnce(std::string_view pattern) -> uintptr_t
    {
        return Search([&] { return g_finder.FindOnce(pattern); });
    }
    void ForgetMisses(void) { g_finder.ForgetMisses(); }

    auto WindowManager(void) -> uintptr_t
    {
        // Asked for every frame by several panels, so the answer is kept here, "not found" too.
        static bool looked       = false;
        static uintptr_t manager = 0;
        if (!looked && Game())
        {
            looked = true;
            if (const uintptr_t at = FindOnce("32DBB9????????E8????????85C08944240C74??8D44240CB9????????50E8????????8BF0"); at != 0)
                manager = host::SafeRead<uint32_t>(at + 3, 0u);
        }
        return manager;
    }

    auto Report(void) -> std::string
    {
        char b[120]{};
        std::snprintf(b, sizeof b, "Game code lookups: %u places, %d searches, %.1f ms since loading.", static_cast<unsigned>(g_finder.Patterns()),
            g_finder.Searches(), g_searchMs);
        return b;
    }
} // namespace farplaneui::gamecode
