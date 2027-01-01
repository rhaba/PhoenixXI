#pragma once
// The icons the game puts beside a name, out of its own files: a picture of 8 x 4 icons named "ustats" in ROM\0\1.DAT.
// Read from the player's installation, so none of the game's art ships with FarplaneUI (pure, tested headless by
// tools/test_gameicons.cpp).
//
// A picture in a DAT: a byte, a name of 16 characters, a BITMAPINFOHEADER (40 bytes, whose bit count is not used here),
// then "3TXD" or "1TXD" (DXT3 or DXT1, backwards), 8 bytes, and the blocks of 4 x 4 pixels, top row first.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace farplaneui::gameicons
{
    inline constexpr const char* kFile           = "ROM\\0\\1.DAT"; // in the folder of FFXiMain.dll
    inline constexpr std::string_view kNameIcons = "menu    ustats  ";
    inline constexpr int kAcross = 8, kDown = 4; // which is which: nameicons.hpp's `sheet`. The linkshell's pearl is grey: the game tints it

    inline constexpr int kIcons = kAcross * kDown;

    struct Icon
    {
        int size{0};               // square
        std::vector<uint8_t> rgba; // straight alpha
        [[nodiscard]] auto At(int x, int y) const -> const uint8_t* { return &rgba[(static_cast<size_t>(y) * static_cast<size_t>(size) + static_cast<size_t>(x)) * 4]; }
    };

    namespace detail
    {
        inline auto U16(const uint8_t* p) -> uint32_t { return p[0] | (static_cast<uint32_t>(p[1]) << 8); }
        inline auto U32(const uint8_t* p) -> uint32_t { return U16(p) | (U16(p + 2) << 16); }

        // One block of 4 x 4 pixels. dxt3: 8 bytes of alpha come first.
        inline void Block(const uint8_t* p, bool dxt3, uint8_t (&out)[16][4])
        {
            const uint8_t* c = dxt3 ? p + 8 : p;
            const uint32_t ends[2] = {U16(c), U16(c + 2)}, picks = U32(c + 4);
            uint32_t colour[4][4]{};
            for (int e = 0; e < 2; ++e)
            {
                colour[e][0] = (ends[e] >> 11) * 255 / 31, colour[e][1] = ((ends[e] >> 5) & 63) * 255 / 63, colour[e][2] = (ends[e] & 31) * 255 / 31;
                colour[e][3] = 255;
            }
            const bool four = dxt3 || ends[0] > ends[1]; // else three colours and a clear one
            for (int i = 0; i < 4 && (four || i < 3); ++i)
            {
                colour[2][i] = four ? (2 * colour[0][i] + colour[1][i]) / 3 : (colour[0][i] + colour[1][i]) / 2;
                colour[3][i] = four ? (colour[0][i] + 2 * colour[1][i]) / 3 : 0;
            }
            colour[2][3] = 255, colour[3][3] = four ? 255 : 0;
            for (int i = 0; i < 16; ++i)
            {
                for (int k = 0; k < 4; ++k)
                    out[i][k] = static_cast<uint8_t>(colour[(picks >> (2 * i)) & 3][k]);
                if (dxt3) // the game's alpha is whole at half: 8 of 15
                    out[i][3] = static_cast<uint8_t>(std::min(255, ((p[i / 2] >> (4 * (i % 2))) & 15) * 34));
            }
        }
    } // namespace detail

    // A DAT's bytes from the first place a name is, so several icons can be found with one search of the file.
    [[nodiscard]] inline auto From(std::span<const uint8_t> dat, std::string_view name) -> std::span<const uint8_t>
    {
        const auto at = std::search(dat.begin(), dat.end(), name.begin(), name.end(), [](uint8_t a, char b) { return a == static_cast<uint8_t>(b); });
        return dat.subspan(static_cast<size_t>(at - dat.begin()));
    }

    // Icon `index` of the picture `name` in a DAT's bytes; nothing when it isn't there as expected (another version of the file).
    [[nodiscard]] inline auto Find(std::span<const uint8_t> dat, std::string_view name, int index) -> std::optional<Icon>
    {
        constexpr size_t kInfo = 40, kHead = kInfo + 12;
        if (index < 0 || index >= kIcons)
            return std::nullopt;
        for (dat = From(dat, name); !dat.empty(); dat = From(dat.subspan(1), name))
        {
            const auto rest = dat.subspan(name.size());
            if (rest.size() < kHead || detail::U32(rest.data()) != kInfo)
                continue; // the name without a picture
            const uint32_t w = detail::U32(rest.data() + 4), h = detail::U32(rest.data() + 8);
            const bool dxt3 = std::memcmp(rest.data() + kInfo, "3TXD", 4) == 0;
            // Room for a texture pack's larger one. An icon is whole blocks.
            if ((!dxt3 && std::memcmp(rest.data() + kInfo, "1TXD", 4) != 0) || w < 32 || w > 2048 || w % 32 != 0 || h * 2 != w)
                return std::nullopt;
            const size_t block = dxt3 ? 16 : 8, side = w / kAcross;
            if (rest.size() - kHead < static_cast<size_t>(w / 4) * (h / 4) * block)
                return std::nullopt;
            Icon icon{static_cast<int>(side), std::vector<uint8_t>(side * side * 4)};
            const size_t left = static_cast<size_t>(index % kAcross) * side, top = static_cast<size_t>(index / kAcross) * side;
            for (size_t by = 0; by < side; by += 4)
                for (size_t bx = 0; bx < side; bx += 4)
                {
                    uint8_t px[16][4];
                    detail::Block(rest.data() + kHead + ((top + by) / 4 * (w / 4) + (left + bx) / 4) * block, dxt3, px);
                    for (size_t i = 0; i < 16; ++i)
                        std::memcpy(&icon.rgba[((by + i / 4) * side + bx + i % 4) * 4], px[i], 4);
                }
            return icon;
        }
        return std::nullopt;
    }

    // The icon cut to what is drawn on it, square, with a clear pixel all round: scaled, nothing bleeds over its edge.
    [[nodiscard]] inline auto Trim(const Icon& icon) -> Icon
    {
        int x0 = icon.size, y0 = icon.size, x1 = -1, y1 = -1;
        const auto pixel = [&icon](int x, int y) { return (static_cast<size_t>(y) * static_cast<size_t>(icon.size) + static_cast<size_t>(x)) * 4; };
        for (int y = 0; y < icon.size; ++y)
            for (int x = 0; x < icon.size; ++x)
                if (icon.rgba[pixel(x, y) + 3] >= 64)
                    x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x), y1 = std::max(y1, y);
        if (x1 < 0)
            return {};
        const int side = std::max(x1 - x0, y1 - y0) + 1, dx = (side - (x1 - x0 + 1)) / 2 + 1, dy = (side - (y1 - y0 + 1)) / 2 + 1;
        Icon out{side + 2, std::vector<uint8_t>(static_cast<size_t>(side + 2) * static_cast<size_t>(side + 2) * 4)};
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                std::memcpy(&out.rgba[(static_cast<size_t>(y - y0 + dy) * static_cast<size_t>(out.size) + static_cast<size_t>(x - x0 + dx)) * 4], &icon.rgba[pixel(x, y)], 4);
        return out;
    }

    // A coloured icon's pixel, a little brighter than the game's: at a name's size on a dark street the bag is hard to see.
    [[nodiscard]] constexpr auto Bright(uint8_t v) -> float { return std::min(1.0f, static_cast<float>(v) * 1.35f / 255.0f); }

    // A grey pixel in the linkshell's colour (0xRRGGBB): as the game tints, twice the product, so a mid grey is the colour itself.
    [[nodiscard]] constexpr auto Tint(uint8_t grey, uint32_t rgb, int channel) -> float
    {
        const uint32_t c = (rgb >> (16 - 8 * channel)) & 0xFF;
        return std::min(1.0f, static_cast<float>(grey * c * 2) / (255.0f * 255.0f));
    }
} // namespace farplaneui::gameicons
