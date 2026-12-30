// FarplaneUI - nameplates in the 3D scene: turning a plate laid out in screen pixels into a camera-facing quad in the
// world, so the scene's depth test hides it behind walls and floors (pure, tested headless by
// tools/test_platebillboard.cpp; drawn by WorldRingRenderer::DrawWorldSprites).
//
// The plate is laid out in back-buffer pixels around the projected anchor (the monster's head), as before. Here the
// anchor is moved toward the camera along its own sight line (so it stays on the same pixel) by `pull` yalms, which
// keeps the monster's own model from covering its plate, and each pixel offset becomes a world offset on the plane
// facing the camera at that depth. Projected again, every corner lands on the pixel the flat plate used.
//
// Matrices are anything with D3DMATRIX's _11.._44 members (row vectors: v' = v * M), as the captured camera is.
#pragma once

#include <cmath>

namespace farplaneui::platebb
{
    struct Vec3
    {
        float x{0}, y{0}, z{0};
    };
    inline auto Add(Vec3 a, Vec3 b) -> Vec3 { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    inline auto Scale(Vec3 a, float k) -> Vec3 { return {a.x * k, a.y * k, a.z * k}; }

    // One plate's frame: corners are origin + right * px + down * py, for a pixel offset (px, py) from the anchor.
    struct Frame
    {
        bool ok{false};
        Vec3 origin, right, down; // world; right and down are one back-buffer pixel long
    };

    template <class M>
    auto ClipW(const M& v, const M& p, Vec3 a) -> float
    {
        const float vx = a.x * v._11 + a.y * v._21 + a.z * v._31 + v._41;
        const float vy = a.x * v._12 + a.y * v._22 + a.z * v._32 + v._42;
        const float vz = a.x * v._13 + a.y * v._23 + a.z * v._33 + v._43;
        const float vw = a.x * v._14 + a.y * v._24 + a.z * v._34 + v._44;
        return vx * p._14 + vy * p._24 + vz * p._34 + vw * p._44;
    }

    // The camera's position in the world, from a rigid view matrix (rotation rows R, translation t: eye = -t * R^T).
    template <class M>
    auto Eye(const M& v) -> Vec3
    {
        return {-(v._41 * v._11 + v._42 * v._12 + v._43 * v._13), -(v._41 * v._21 + v._42 * v._22 + v._43 * v._23),
            -(v._41 * v._31 + v._42 * v._32 + v._43 * v._33)};
    }

    // `anchor` in world space, the back buffer `screenW` x `screenH`, `pull` yalms toward the camera (never more than
    // half the way there).
    template <class M>
    auto MakeFrame(const M& view, const M& proj, float screenW, float screenH, Vec3 anchor, float pull) -> Frame
    {
        Frame f{};
        if (screenW < 1.0f || screenH < 1.0f || std::fabs(proj._11) < 1e-6f || std::fabs(proj._22) < 1e-6f)
            return f;
        const Vec3 eye  = Eye(view);
        const Vec3 to   = {eye.x - anchor.x, eye.y - anchor.y, eye.z - anchor.z};
        const float len = std::sqrt(to.x * to.x + to.y * to.y + to.z * to.z);
        if (len < 1e-3f)
            return f;
        const float t    = std::fmin(pull, len * 0.5f) / len;
        const Vec3 moved = Add(anchor, Scale(to, t));
        const float w    = ClipW(view, proj, moved);
        if (w <= 0.01f)
            return f;
        // World length of one pixel at this depth, across and down. The view's x row is screen right (when proj._11
        // is positive) and its y row screen up (when proj._22 is positive).
        const float sx = 2.0f * w / (proj._11 * screenW);
        const float sy = 2.0f * w / (proj._22 * screenH);
        f.origin       = moved;
        f.right        = {view._11 * sx, view._21 * sx, view._31 * sx};
        f.down         = {-view._12 * sy, -view._22 * sy, -view._32 * sy};
        f.ok           = true;
        return f;
    }

    inline auto At(const Frame& f, float px, float py) -> Vec3 { return Add(f.origin, Add(Scale(f.right, px), Scale(f.down, py))); }

    // A world point as a pre-transformed (XYZRHW) vertex: Direct3D 8 pixel, depth, 1/w.
    struct ScreenPoint
    {
        bool ok{false};
        float x{0}, y{0}, z{0}, rhw{1};
    };

    // Where `a` shows in viewport `vp` (anything with D3DVIEWPORT8's members), with the depth the 3D pipeline gives it.
    // Not ok when it is behind the camera or outside the depth range, where the pipeline would clip it.
    template <class M, class V>
    auto ToScreen(const M& view, const M& proj, const V& vp, Vec3 a) -> ScreenPoint
    {
        ScreenPoint s{};
        const float w = ClipW(view, proj, a);
        if (w <= 0.01f)
            return s;
        const float vx = a.x * view._11 + a.y * view._21 + a.z * view._31 + view._41;
        const float vy = a.x * view._12 + a.y * view._22 + a.z * view._32 + view._42;
        const float vz = a.x * view._13 + a.y * view._23 + a.z * view._33 + view._43;
        const float vw = a.x * view._14 + a.y * view._24 + a.z * view._34 + view._44;
        const float nx = (vx * proj._11 + vy * proj._21 + vz * proj._31 + vw * proj._41) / w;
        const float ny = (vx * proj._12 + vy * proj._22 + vz * proj._32 + vw * proj._42) / w;
        const float nz = (vx * proj._13 + vy * proj._23 + vz * proj._33 + vw * proj._43) / w;
        if (nz < 0.0f || nz > 1.0f)
            return s;
        // Direct3D 8 pixel centres sit on whole numbers: half a pixel back puts the plate's texels on whole pixels.
        s.x   = static_cast<float>(vp.X) + (nx + 1.0f) * 0.5f * static_cast<float>(vp.Width) - 0.5f;
        s.y   = static_cast<float>(vp.Y) + (1.0f - ny) * 0.5f * static_cast<float>(vp.Height) - 0.5f;
        s.z   = vp.MinZ + nz * (vp.MaxZ - vp.MinZ);
        s.rhw = 1.0f / w;
        s.ok  = true;
        return s;
    }
} // namespace farplaneui::platebb
