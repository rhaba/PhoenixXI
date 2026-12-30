#pragma once
// Where a character's head is, for the name over it (pure, tested headless by tools/test_headanchor.cpp).
//
// The game puts a name straight over the spot the character stands on, at a height set for the model. Someone who leans,
// as players at rest do, has their head beside that. The model also has a point on top of its head, which moves with it:
// where that rests is where the name goes (Rest).
//
// From our own reading of the client's code and memory (name method at RVA 0xD04C0, point lookup at 0x2A750, table at
// 0x351F0), checked on Humes and a Mithra in Bastok Markets:
//   actor:    +0x6B8 skeleton, +0x768 the mount's actor, +0x8A7 (a byte) which point the name uses: 2, over the standing spot
//   skeleton: +0x0C pointer to the pointer to the model's skeleton data, +0x14 the bones' matrices, 0x40 bytes each, already
//             in the scene's coordinates (row vectors)
//   data:     +0x32 how many bones (u16), +0x34 the bones, 30 bytes each, then how many points (u16, and two bytes), then
//             the points, 26 bytes each: bone (i16), rotation (3 floats), offset from the bone (3 floats)
// Nothing is taken on trust: whatever doesn't fit gives no head, and the name stays where the game wants it.

#include <cmath>
#include <cstdint>
#include <cstring>

namespace farplaneui::headanchor
{
    struct Vec3
    {
        float x{0}, y{0}, z{0}; // y grows downwards
    };
    inline constexpr uintptr_t kActorSkeleton = 0x6B8, kActorMount = 0x768, kActorNamePoint = 0x8A7;
    inline constexpr uintptr_t kSkeletonData = 0x0C, kSkeletonBones = 0x14, kBoneBytes = 0x40;
    inline constexpr uintptr_t kDataBoneCount = 0x32, kDataBones = 0x34, kDataBoneBytes = 30, kPointBytes = 26, kPointOffset = 14;
    inline constexpr uint32_t kOverStandingSpot = 2, kTopOfHead = 5;
    inline constexpr uint32_t kMostBones = 512;

    // `memory.U32(address)` and `memory.U8(address, fallback)` read the game; 0 and the fallback for what can't be read.
    template <typename Memory>
    [[nodiscard]] auto Read(const Memory& memory, uintptr_t actor, Vec3& head) -> bool
    {
        const auto number = [&memory](uintptr_t at) {
            const auto bits = static_cast<uint32_t>(memory.U32(at));
            float f         = 0.0f;
            std::memcpy(&f, &bits, sizeof f);
            return f;
        };
        if (actor == 0 || memory.U8(actor + kActorNamePoint, 0) != kOverStandingSpot || memory.U32(actor + kActorMount) != 0)
            return false;
        const uintptr_t skeleton = memory.U32(actor + kActorSkeleton);
        const uintptr_t handle   = skeleton != 0 ? memory.U32(skeleton + kSkeletonData) : 0;
        const uintptr_t matrices = skeleton != 0 ? memory.U32(skeleton + kSkeletonBones) : 0;
        const uintptr_t data     = handle != 0 ? memory.U32(handle) : 0;
        if (matrices == 0 || data == 0)
            return false;
        const uint32_t bones   = static_cast<uint32_t>(memory.U32(data + kDataBoneCount) & 0xFFFF);
        const uintptr_t points = data + kDataBones + bones * kDataBoneBytes;
        if (bones == 0 || bones > kMostBones || (memory.U32(points) & 0xFFFF) <= kTopOfHead)
            return false;
        const uintptr_t point = points + 4 + kTopOfHead * kPointBytes;
        const uint32_t bone   = static_cast<uint32_t>(memory.U32(point) & 0xFFFF);
        if (bone >= bones)
            return false;
        const uintptr_t m = matrices + bone * kBoneBytes;
        const float off[3] = {number(point + kPointOffset), number(point + kPointOffset + 4), number(point + kPointOffset + 8)};
        float out[3]{};
        for (uintptr_t axis = 0; axis < 3; ++axis)
            out[axis] = off[0] * number(m + 4 * axis) + off[1] * number(m + 0x10 + 4 * axis) + off[2] * number(m + 0x20 + 4 * axis) + number(m + 0x30 + 4 * axis);
        head = {out[0], out[1], out[2]};
        return true;
    }

    // How far the name moves from where the game wants it (`name`, over the spot at height `feet`) to sit over `head`.
    // None for a point that can't be a standing or sitting character's head: a door's, or someone's lying on the ground.
    [[nodiscard]] inline auto Shift(Vec3 name, float feet, Vec3 head) -> Vec3
    {
        constexpr float kAbove = 0.02f;    // yalms of air over the head
        constexpr float kLowest = 0.25f;   // of the name's height: someone on the floor sits at 0.4
        constexpr float kHighest = 0.5f, kFarthest = 1.5f; // yalms over the name, and to the side
        const float height = feet - name.y, over = feet - head.y;
        const float dx = head.x - name.x, dz = head.z - name.z;
        // Written so that a NaN fails.
        if (!(height > 0.0f && over >= height * kLowest && over <= height + kHighest && dx * dx + dz * dz <= kFarthest * kFarthest))
            return {};
        return {dx, head.y - kAbove - name.y, dz};
    }

    // A name's shift as drawn. The game's names never move with an action, and neither does this: it goes to where the head
    // rests (standing, sitting, kneeling) once that has been still for a moment, and holds through everything else.
    class Rest
    {
        Vec3 held_, shown_, still_; // turned with the character: x along its side, z along its front
        float stillFor_{0};
        bool begun_{false};

    public:
        // `to`: the shift over the head now. `yaw`: which way the character faces. `busy`: fighting or on the move.
        // `dt`: seconds since the last time. Returns the shift to draw with.
        auto Next(Vec3 to, float yaw, bool busy, float dt) -> Vec3
        {
            constexpr float kStill = 0.05f, kStillFor = 1.0f, kSettle = 0.25f; // yalms, seconds, seconds
            constexpr float kUsual = 0.35f; // yalms: more than that at first sight is an action, not how someone stands
            const float s = std::sin(yaw), c = std::cos(yaw);
            const Vec3 own{to.x * s + to.z * c, to.y, to.z * s - to.x * c};
            const auto near_ = [&own](Vec3 v, float d) { return std::fabs(own.x - v.x) < d && std::fabs(own.y - v.y) < d && std::fabs(own.z - v.z) < d; };
            if (!begun_)
            {
                begun_ = true;
                still_ = own;
                if (near_({}, kUsual))
                    held_ = shown_ = own;
            }
            stillFor_ = !busy && near_(still_, kStill) ? stillFor_ + dt : 0.0f;
            if (stillFor_ <= 0.0f)
                still_ = own;
            else if (stillFor_ >= kStillFor)
                held_ = still_;
            const float k = 1.0f - std::exp(-(dt > 0.0f ? dt : 0.0f) / kSettle);
            shown_ = {shown_.x + (held_.x - shown_.x) * k, shown_.y + (held_.y - shown_.y) * k, shown_.z + (held_.z - shown_.z) * k};
            return {shown_.x * s - shown_.z * c, shown_.y, shown_.x * c + shown_.z * s};
        }
    };
} // namespace farplaneui::headanchor
