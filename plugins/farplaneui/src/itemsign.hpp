/**
 * Farplane UI - who signed an item, as the game shows it on a crafted piece.
 *
 * The maker's name is in the item's extra data: six bits a letter, high bits first, 0 at the end, then 0-9, A-Z, a-z.
 * It starts at 0x0C, in furnishings at 0x0A (Ashita's addon library ffxi/itemdata.lua reads them there). Other items keep
 * their own data in those bytes, so only the kinds that can be signed are read, and only what reads as a player's name.
 *
 * No Ashita here, so tools/test_itemsign.cpp checks it headless.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace farplaneui::itemsign
{
    // IItem::Type, and IItem::Flags' bit for an item that can be signed.
    constexpr uint32_t kTypeWeapon = 4, kTypeArmor = 5, kTypeLinkshell = 6, kTypeFurnishing = 10;
    constexpr uint32_t kFlagInscribable = 0x0020;
    constexpr size_t kExtraSize = 24;   // of the item's extra data, what the server sends
    constexpr size_t kMinName = 3, kMaxName = 15;

    // The name packed from `offset` on, or "" when it isn't one.
    inline auto Decode(const uint8_t* extra, size_t offset) -> std::string
    {
        std::string out;
        for (size_t bit = offset * 8; bit + 6 <= kExtraSize * 8; bit += 6)
        {
            uint32_t v = 0;
            for (size_t i = bit; i < bit + 6; ++i)
                v = (v << 1) | ((extra[i / 8] >> (7 - i % 8)) & 1u);
            if (v == 0)
                break;
            if (v <= 10 || v > 62)
                return {}; // a digit or no letter at all: not a player's name
            out += static_cast<char>(v <= 36 ? 'A' + (v - 11) : 'a' + (v - 37));
        }
        const bool name = out.size() >= kMinName && out.size() <= kMaxName && out[0] <= 'Z';
        return name ? out : std::string{};
    }

    // Who signed the item, or "" for nobody. `extra` holds at least kExtraSize bytes.
    inline auto Signer(const uint8_t* extra, uint32_t type, uint32_t flags) -> std::string
    {
        if (extra == nullptr)
            return {};
        const bool gear = type == kTypeWeapon || type == kTypeArmor;
        if (type == kTypeFurnishing)
            return Decode(extra, 0x0A);
        if (!gear && (type == kTypeLinkshell || (flags & kFlagInscribable) == 0))
            return {};
        if (gear && extra[0] == 3 && extra[1] >= 0x80) // fixed augments: their own data is there
            return {};
        return Decode(extra, 0x0C);
    }
} // namespace farplaneui::itemsign
