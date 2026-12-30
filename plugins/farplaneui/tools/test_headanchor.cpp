// Tests for src/headanchor.hpp: the head's place comes out of the game's data, and only when that data fits.
#include "headanchor.hpp"

#include <cstdio>
#include <cstdlib>
#include <limits>
#include <map>
#include <string>

namespace
{
    // Game memory by the byte: what isn't there can't be read.
    struct Memory
    {
        std::map<uintptr_t, uint8_t> at;
        void Put(uintptr_t a, uint32_t v, int bytes = 4)
        {
            for (int i = 0; i < bytes; ++i)
                at[a + static_cast<uintptr_t>(i)] = static_cast<uint8_t>(v >> (8 * i));
        }
        void Put(uintptr_t a, float f)
        {
            uint32_t v = 0;
            std::memcpy(&v, &f, sizeof v);
            Put(a, v);
        }
        auto U8(uintptr_t a, uint8_t fallback) const -> uint8_t { const auto i = at.find(a); return i != at.end() ? i->second : fallback; }
        auto U32(uintptr_t a) const -> uintptr_t
        {
            uint32_t v = 0;
            for (int i = 0; i < 4; ++i)
                v |= static_cast<uint32_t>(U8(a + static_cast<uintptr_t>(i), 0)) << (8 * i);
            return v;
        }
    };
    constexpr uintptr_t kActor = 0x10000, kSkeleton = 0x20000, kHandle = 0x30000, kData = 0x40000, kBones = 0x50000;
    constexpr uint32_t kBoneCount = 94, kHeadBone = 52;
    constexpr uintptr_t kPoints = kData + 0x34 + kBoneCount * 30, kHead = kPoints + 4 + 5 * 26;

    // A character whose head bone is at (-113, -6, -108.8), turned a quarter: the bone's x is the scene's -y (up).
    auto Character() -> Memory
    {
        Memory m;
        m.Put(kActor + 0x6B8, static_cast<uint32_t>(kSkeleton));
        m.Put(kActor + 0x8A7, 2u, 1);
        m.Put(kSkeleton + 0x0C, static_cast<uint32_t>(kHandle));
        m.Put(kSkeleton + 0x14, static_cast<uint32_t>(kBones));
        m.Put(kHandle, static_cast<uint32_t>(kData));
        m.Put(kData + 0x32, kBoneCount, 2);
        m.Put(kPoints, 128u, 2);
        m.Put(kHead, kHeadBone, 2);
        m.Put(kHead + 14, 0.18f);
        const uintptr_t b = kBones + kHeadBone * 0x40;
        m.Put(b + 0x04, -1.05f);
        m.Put(b + 0x30, -113.0f), m.Put(b + 0x34, -6.0f), m.Put(b + 0x38, -108.8f);
        return m;
    }
} // namespace

int main()
{
    int failures = 0;
    const auto check = [&failures](bool ok, const std::string& what) {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    };
    const auto near_ = [](float a, float b) { return std::fabs(a - b) < 0.001f; };
    namespace ha = farplaneui::headanchor;

    ha::Vec3 h;
    check(ha::Read(Character(), kActor, h) && near_(h.x, -113.0f) && near_(h.y, -6.189f) && near_(h.z, -108.8f), "the point on the head, through its bone");
    const auto without = [&](const std::string& what, auto&& change) {
        Memory m = Character();
        change(m);
        ha::Vec3 none{7, 7, 7};
        check(!ha::Read(m, kActor, none) && none.x == 7, what);
    };
    check(!ha::Read(Memory{}, 0, h) && !ha::Read(Memory{}, kActor, h), "nobody, and nothing readable");
    without("a name that follows another point", [](Memory& m) { m.Put(kActor + 0x8A7, 3u, 1); });
    without("on a mount", [](Memory& m) { m.Put(kActor + 0x768, 0x1234u); });
    without("no skeleton", [](Memory& m) { m.Put(kActor + 0x6B8, 0u); });
    without("no bones' places", [](Memory& m) { m.Put(kSkeleton + 0x14, 0u); });
    without("no data", [](Memory& m) { m.Put(kHandle, 0u); });
    without("no bones", [](Memory& m) { m.Put(kData + 0x32, 0u, 2); });
    without("a bone count that can't be", [](Memory& m) { m.Put(kData + 0x32, 0xFFFFu, 2); });
    without("a model with fewer points", [](Memory& m) { m.Put(kPoints, 5u, 2); });
    without("a bone it doesn't have", [](Memory& m) { m.Put(kHead, kBoneCount, 2); });

    // Claude at rest: name 2.1 yalms over the spot, head 1.889 up and 0.11 to the side.
    const ha::Vec3 name{-112.957f, -6.389f, -108.855f};
    const float feet = -4.289f;
    const auto s     = ha::Shift(name, feet, {-113.029f, -6.178f, -108.771f});
    check(near_(s.x, -0.072f) && near_(s.z, 0.084f) && near_(s.y, 0.191f), "over the head, just above it");
    const auto none = [&](ha::Vec3 head) { const auto n = ha::Shift(name, feet, head); return n.x == 0 && n.y == 0 && n.z == 0; };
    check(!none({-112.9f, -5.6f, -108.8f}), "kneeling: the name comes down");
    check(!none({-112.9f, -5.13f, -108.8f}), "sitting on the floor: too");
    check(none({-112.9f, -4.5f, -108.8f}), "on the ground: the game's place");
    check(none({-112.9f, -7.5f, -108.8f}), "far over the name");
    check(none({-110.9f, -6.1f, -108.8f}), "far to the side");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    check(none({nan, -6.1f, -108.8f}) && none({-112.9f, nan, -108.8f}), "no number");
    const auto flat = ha::Shift({0, -4.0f, 0}, -4.0f, {0, -4.0f, 0});
    check(flat.y == 0, "a name on the ground stays");

    // Rest: 30 frames a second, facing the same way.
    constexpr float kFrame = 1.0f / 30.0f, kYaw = -3.008f;
    const auto same = [&](ha::Vec3 a, ha::Vec3 b) { return std::fabs(a.x - b.x) < 0.002f && std::fabs(a.y - b.y) < 0.002f && std::fabs(a.z - b.z) < 0.002f; };
    const ha::Vec3 stand{-0.072f, 0.191f, 0.084f}, sit{0.1f, 1.2f, -0.2f};
    ha::Rest r;
    check(same(r.Next(stand, kYaw, false, 0.0f), stand), "over the head from the first frame");
    bool steady = true;
    for (int i = 0; i < 90; ++i)
    {
        const float t = static_cast<float>(i) * kFrame;
        steady &= same(r.Next({stand.x, stand.y - 0.6f * std::sin(t * 4.0f), stand.z + 0.2f * std::sin(t * 7.0f)}, kYaw, false, kFrame), stand);
    }
    check(steady, "jumping and swinging: the name stays");
    for (int i = 0; i < 90; ++i)
        steady &= same(r.Next({0.3f, 0.25f, 0.3f}, kYaw, true, kFrame), stand);
    check(steady, "a fighting stance or a run, however even: the name stays");
    ha::Vec3 at;
    float most = 0.0f;
    for (int i = 0; i < 75; ++i)
    {
        const auto next = r.Next(sit, kYaw, false, kFrame);
        if (i > 0)
            most = std::fmax(most, std::fabs(next.y - at.y));
        if (i == 24)
            check(same(next, stand), "someone sits down: not at once");
        at = next;
    }
    check(near_(std::round(at.y * 100) / 100, 1.2f) || std::fabs(at.y - 1.2f) < 0.02f, "and then the name is over them");
    check(most < 0.2f, "without a jump");
    // Turned halfway round, the shift turns along.
    ha::Rest turned;
    turned.Next(stand, 0.4f, false, 0.0f);
    check(same(turned.Next({-stand.x, stand.y, -stand.z}, 0.4f + 3.14159265f, false, 0.0f), {-stand.x, stand.y, -stand.z}), "turns with the character");
    ha::Rest middle;
    check(same(middle.Next({0.0f, -0.9f, 0.0f}, kYaw, false, 0.0f), {}), "first seen in the air: the game's place");

    if (failures == 0)
        std::printf("headanchor: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
