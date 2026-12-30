// Headless test for src/itemsign.hpp (who signed an item).
#include "itemsign.hpp"

#include <array>
#include <cstdio>
#include <string>

using namespace farplaneui::itemsign;

namespace
{
    int failures = 0, checks = 0;
    void Check(bool ok, const std::string& what)
    {
        ++checks;
        if (!ok)
        {
            ++failures;
            std::printf("FAIL: %s\n", what.c_str());
        }
    }

    using Extra = std::array<uint8_t, 28>;

    // A name as the server packs it: its place in the alphabet from 1, six bits each, high bits first.
    Extra Sign(const std::string& name, size_t offset)
    {
        const std::string alphabet = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
        Extra e{};
        size_t bit = offset * 8;
        for (const char c : name)
        {
            const size_t v = alphabet.find(c) + 1;
            for (int i = 5; i >= 0; --i, ++bit)
                if ((v >> i) & 1u)
                    e[bit / 8] = static_cast<uint8_t>(e[bit / 8] | (0x80u >> (bit % 8)));
        }
        return e;
    }
} // namespace

int main()
{
    // Worked by hand: B o b = 12 51 38 = 001100 110011 100110.
    Extra bob{};
    bob[12] = 51;
    bob[13] = 57;
    bob[14] = 128;
    Check(Signer(bob.data(), kTypeArmor, 0) == "Bob", "Bob, worked by hand");
    Check(Sign("Bob", 12) == bob, "the test packs names the same way");

    for (const char* n : {"Spongeh", "Retainer", "Abcdefghijklmno", "Zyxwvutsrqponml"})
        Check(Signer(Sign(n, 12).data(), kTypeWeapon, 0) == n, n);
    Check(Signer(Sign("Retainer", 10).data(), kTypeFurnishing, 0) == "Retainer", "furnishings, two bytes earlier");
    Check(Signer(Sign("Retainer", 12).data(), 7, kFlagInscribable) == "Retainer", "other things that can be signed");

    Check(Signer(Extra{}.data(), kTypeArmor, 0).empty() && Signer(nullptr, kTypeArmor, 0).empty(), "not signed");
    Check(Signer(bob.data(), 7, 0).empty(), "an item that can't be signed");
    Check(Signer(bob.data(), kTypeLinkshell, kFlagInscribable).empty(), "a linkshell's own data");
    Extra fixed = bob;
    fixed[0] = 3;
    fixed[1] = 0x83;
    Check(Signer(fixed.data(), kTypeArmor, 0).empty(), "fixed augments");
    Extra full{};
    full.fill(0xFF);
    Check(Signer(full.data(), kTypeArmor, 0).empty(), "no letters");
    for (const char* n : {"Bo", "bob", "Bob7", "Abcdefghijklmnop"})
        Check(Signer(Sign(n, 12).data(), kTypeArmor, 0).empty(), std::string("no player's name: ") + n);

    std::printf("itemsign: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
