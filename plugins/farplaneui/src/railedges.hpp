// FarplaneUI - how wide the tabs at the screen's edges are, for addons that draw there too (pure, tested headless by
// tools/test_railedges.cpp).
//
// Tsunagi's themed menus open at the right edge, over our tabs. kEvent (IPluginManager::RaiseEvent) tells them how much to
// leave free: when it changes and about once a second. An addon drops it when it stops coming, so nothing has to be said
// when we unload or the UI is hidden.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace farplaneui
{
    class RailEdges
    {
    public:
        static constexpr const char* kEvent  = "farplaneui_edges";
        static constexpr uint64_t kRepeatMs = 1000;
        using Bytes                         = std::array<uint8_t, 4>; // left, then right: px, 2 bytes each, low byte first

        // Once a frame, with each side's width (0 without tabs). True when Data() is to be sent.
        auto Next(float left, float right, uint64_t now) -> bool
        {
            const Bytes b = Pack(left, right);
            if (sent_ && b == data_ && now - at_ < kRepeatMs)
                return false;
            data_ = b, at_ = now, sent_ = true;
            return true;
        }
        [[nodiscard]] auto Data(void) const -> const Bytes& { return data_; }

    private:
        static auto Pack(float left, float right) -> Bytes
        {
            const auto px = [](float v) { return static_cast<uint16_t>(std::clamp(v, 0.0f, 65535.0f)); };
            const uint16_t l = px(left), r = px(right);
            return {static_cast<uint8_t>(l), static_cast<uint8_t>(l >> 8), static_cast<uint8_t>(r), static_cast<uint8_t>(r >> 8)};
        }
        Bytes data_{};
        uint64_t at_{0};
        bool sent_{false};
    };
} // namespace farplaneui
