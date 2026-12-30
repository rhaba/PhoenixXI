/**
 * Farplane UI - progress bars (resources\farplaneui\bars\, see assets/bars/README in the art drop).
 *
 *   Themed    the Timers, the cast bar and the fishing bar: frame_bar_9slice.png (3px margins) with the dock theme's
 *             light fill_<fill>_white.png inside, multiplied by the bar's own colour (spells blue, short timers red...),
 *             so meaning survives the theme. Hatch and stone tile (u = width / 256); hatch scrolls.
 *   Classic   every other bar (HP / MP / TP, points, ticks, enemy list, alliance): dark border, dark track, solid fill.
 *   ComboBar  the ready-made 256x20 pill / chamfer strips, cropped to the progress, both 3-sliced horizontally.
 */
#include "common.hpp"
#include "../ember.hpp"

#include <chrono>
#include <cstring>

namespace farplaneui::mod
{
    namespace
    {

        auto Seconds(void) -> double
        {
            using namespace std::chrono;
            return duration<double>(steady_clock::now().time_since_epoch()).count();
        }

        // Horizontal 3-slice of a strip texture over [pos, pos+size], drawn only up to `crop` pixels.
        void Slice3(host::Gui* gui, IDirect3DTexture8* tex, float texW, const ImVec2& pos, const ImVec2& size, float srcMargin, float crop,
            const Rgba& tint, float alpha)
        {
            const float m = std::min(srcMargin * size.y / 20.0f, size.x * 0.5f); // caps keep their aspect
            const float d[4] = {0.0f, m, size.x - m, size.x};
            const float s[4] = {0.0f, srcMargin, texW - srcMargin, texW};
            for (int i = 0; i < 3; ++i)
            {
                const float d0 = d[i], d1 = std::min(d[i + 1], crop);
                if (d1 <= d0)
                    break;
                const float u1 = s[i] + (s[i + 1] - s[i]) * (d1 - d0) / std::max(0.001f, d[i + 1] - d0);
                ui::ImageAt(gui, tex, ImVec2(pos.x + d0, pos.y), ImVec2(d1 - d0, size.y), ImVec2(s[i] / texW, 0), ImVec2(u1 / texW, 1), tint, alpha);
            }
        }
    } // namespace

    void DrawBar(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float frac, const Rgba& color, float alpha, bool themed)
    {
        frac = std::clamp(frac, 0.0f, 1.0f);
        if (themed)
        {
            const char* fill = ember::DockThemeBarFill(ember::CurrentDockTheme());
            char name[64]{}; // called ~20+ times a frame: no path string, Under() finds the texture
            ::sprintf_s(name, "fill_%s_white", fill);
            UINT fw = 0, fh = 0, gw = 0, gh = 0;
            IDirect3DTexture8* frame = ctx.textures->Under(ctx.resourceDir, "bars\\", "frame_bar_9slice", &fw, &fh);
            IDirect3DTexture8* tex   = ctx.textures->Under(ctx.resourceDir, "bars\\", name, &gw, &gh);
            if (frame != nullptr && tex != nullptr)
            {
                const float m = std::min(3.0f, size.y * 0.25f);
                ui::NineSlice(gui, frame, fw, fh, ImVec2(pos.x - m, pos.y - m), ImVec2(size.x + 2 * m, size.y + 2 * m), 3.0f, m, Rgba{1, 1, 1, 1}, alpha);
                const float w = size.x * frac;
                if (w > 0.0f)
                {
                    const bool hatch = std::strcmp(fill, "hatch") == 0;
                    const bool tile  = hatch || std::strcmp(fill, "stone") == 0;
                    float u0 = 0.0f, u1 = 1.0f;
                    if (tile)
                    {
                        u1 = w / 256.0f;
                        if (hatch)
                        {
                            const float scroll = static_cast<float>(std::fmod(Seconds() * 24.0 / 256.0, 1.0));
                            u0 -= scroll, u1 -= scroll;
                        }
                    }
                    ui::ImageAt(gui, tex, pos, ImVec2(w, size.y), ImVec2(u0, 0), ImVec2(u1, 1), color, alpha);
                }
                return;
            }
        }
        // Classic (also the fallback if the art is missing).
        ui::ImageAt(gui, ctx.white, ImVec2(pos.x - 1, pos.y - 1), ImVec2(size.x + 2, size.y + 2), ImVec2(0, 0), ImVec2(1, 1), Rgba{0.03f, 0.03f, 0.06f, 1}, 0.85f * alpha);
        ui::ImageAt(gui, ctx.white, pos, size, ImVec2(0, 0), ImVec2(1, 1), Rgba{0.20f, 0.17f, 0.22f, 1}, 0.9f * alpha);
        if (frac > 0.0f)
            ui::ImageAt(gui, ctx.white, pos, ImVec2(size.x * frac, size.y), ImVec2(0, 0), ImVec2(1, 1), color, alpha);
    }

    void ComboBar(Context& ctx, host::Gui* gui, const ImVec2& pos, const ImVec2& size, float frac, const char* shape, const char* fill, float alpha)
    {
        UINT tw = 0, th = 0, fw = 0, fh = 0;
        char name[64]{};
        ::sprintf_s(name, "%s_track", shape);
        IDirect3DTexture8* track = ctx.textures->Under(ctx.resourceDir, "bars\\combos\\", name, &tw, &th);
        ::sprintf_s(name, "%s_%s", shape, fill);
        IDirect3DTexture8* full = ctx.textures->Under(ctx.resourceDir, "bars\\combos\\", name, &fw, &fh);
        if (track == nullptr || full == nullptr || tw == 0 || fw == 0)
        {
            DrawBar(ctx, gui, pos, size, frac, art::ember, alpha, false);
            return;
        }
        const float margin = std::strcmp(shape, "pill") == 0 ? 10.0f : 5.0f;
        Slice3(gui, track, static_cast<float>(tw), pos, size, margin, size.x, Rgba{1, 1, 1, 1}, alpha);
        if (frac > 0.0f)
            Slice3(gui, full, static_cast<float>(fw), pos, size, margin, size.x * std::clamp(frac, 0.0f, 1.0f), Rgba{1, 1, 1, 1}, alpha);
    }

} // namespace farplaneui::mod
