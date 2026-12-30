// FarplaneUI - the game's count of its traffic with the server (pure, tested headless by tools/test_netreadout.cpp).
//
// The game keeps three int32 in its network object: bytes received a second, bytes sent a second, and the connection's
// quality, 0 to 100. The code drawing its own readout ("menu    netstat ") has where they are: kDraw finds that code, and
// the object's pointer and their place in it are read from there, since that place differs between client versions.
#pragma once

#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>

namespace farplaneui::netreadout
{
    // sub esp,10h; mov eax,[game]; push esi; test eax,eax; push edi; mov [esp+8],ecx; jz; mov eax,[network]; push ebx;
    // add eax,<their place>; push ebp; push eax; call
    inline constexpr const char* kDraw = "83EC10A1????????5685C057894C24080F84????????A1????????5305????00005550E8";
    inline constexpr uintptr_t kNetworkAt = 0x17, kPlaceAt = 0x1D; // in that code

    inline constexpr int32_t kMostBytes = 10'000'000; // a second; more isn't a count
    inline constexpr int32_t kFair = 30, kGood = 60;  // quality where the game's arrows turn from red to yellow, and to green

    struct Traffic
    {
        int32_t received{0}, sent{0}, quality{0};
    };
    enum class Level
    {
        None, // nothing arrives
        Poor,
        Fair,
        Good,
    };

    // `draw`: where kDraw was found. `memory.U32(address)` gives 0 for what can't be read. Nothing before the game has a
    // network object, or when the numbers can't be these.
    template <typename Memory>
    [[nodiscard]] auto Read(const Memory& memory, uintptr_t draw) -> std::optional<Traffic>
    {
        if (draw == 0)
            return std::nullopt;
        const uintptr_t pointer = memory.U32(draw + kNetworkAt);
        const uintptr_t network = pointer != 0 ? memory.U32(pointer) : 0;
        if (network == 0)
            return std::nullopt;
        const uintptr_t at = network + memory.U32(draw + kPlaceAt);
        const auto number  = [&](uintptr_t i) { return static_cast<int32_t>(static_cast<uint32_t>(memory.U32(at + i * 4))); };
        const Traffic t{number(0), number(1), number(2)};
        const auto count = [](int32_t v) { return v >= 0 && v <= kMostBytes; };
        if (!count(t.received) || !count(t.sent) || t.quality < 0 || t.quality > 100)
            return std::nullopt;
        return t;
    }

    [[nodiscard]] constexpr auto LevelOf(int32_t quality) -> Level
    {
        return quality <= 0 ? Level::None : quality < kFair ? Level::Poor : quality < kGood ? Level::Fair : Level::Good;
    }

    // Short enough for its column: 950, 1.2k, 34k, 1.5M.
    [[nodiscard]] inline auto Short(int32_t bytes) -> std::string
    {
        char b[16]{};
        const double v = bytes;
        if (bytes < 1000)
            std::snprintf(b, sizeof b, "%d", static_cast<int>(bytes));
        else if (bytes < 9'950)
            std::snprintf(b, sizeof b, "%.1fk", v / 1e3);
        else if (bytes < 999'500)
            std::snprintf(b, sizeof b, "%.0fk", v / 1e3);
        else
            std::snprintf(b, sizeof b, "%.1fM", v / 1e6);
        return b;
    }
} // namespace farplaneui::netreadout
