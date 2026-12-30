// QuadBatch must look like the ID3DXSprite draws it replaced, in a couple of draw calls. Draws the same
// pictures both ways on a real Direct3D 8 device and compares every pixel. Exit 77 (skipped): no device here.
#include "quadbatch.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

using farplaneui::QuadBatch;

namespace
{
    constexpr UINT kSize = 512;
    int g_failed         = 0;

    void Check(bool ok, const char* what)
    {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
        g_failed += ok ? 0 : 1;
    }

    struct Picture
    {
        int tex;
        float x, y, w, h;
        D3DCOLOR color;
    };

    // A soft round spot, like artkit's mote and dot
    auto MakeSpot(IDirect3DDevice8* device, UINT size, float edge) -> IDirect3DTexture8*
    {
        IDirect3DTexture8* tex = nullptr;
        if (FAILED(device->CreateTexture(size, size, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex)))
            return nullptr;
        D3DLOCKED_RECT lr{};
        if (FAILED(tex->LockRect(0, &lr, nullptr, 0)))
            return nullptr;
        for (UINT y = 0; y < size; ++y)
            for (UINT x = 0; x < size; ++x)
            {
                const float dx = (static_cast<float>(x) + 0.5f) / static_cast<float>(size) * 2.0f - 1.0f;
                const float dy = (static_cast<float>(y) + 0.5f) / static_cast<float>(size) * 2.0f - 1.0f;
                const float a  = std::clamp((1.0f - (dx * dx + dy * dy)) * edge, 0.0f, 1.0f);
                std::memcpy(static_cast<uint8_t*>(lr.pBits) + y * static_cast<UINT>(lr.Pitch) + x * 4, "\xFF\xFF\xFF", 3);
                static_cast<uint8_t*>(lr.pBits)[y * static_cast<UINT>(lr.Pitch) + x * 4 + 3] = static_cast<uint8_t>(a * 255.0f);
            }
        tex->UnlockRect(0);
        return tex;
    }

    auto Pixels(IDirect3DDevice8* device) -> std::vector<uint8_t>
    {
        std::vector<uint8_t> out;
        IDirect3DSurface8 *back = nullptr, *copy = nullptr;
        if (SUCCEEDED(device->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &back)) &&
            SUCCEEDED(device->CreateImageSurface(kSize, kSize, D3DFMT_X8R8G8B8, &copy)) && SUCCEEDED(device->CopyRects(back, nullptr, 0, copy, nullptr)))
        {
            D3DLOCKED_RECT lr{};
            if (SUCCEEDED(copy->LockRect(&lr, nullptr, D3DLOCK_READONLY)))
            {
                for (UINT y = 0; y < kSize; ++y)
                    for (UINT x = 0; x < kSize * 4; ++x)
                        if (x % 4 != 3)
                            out.push_back(static_cast<const uint8_t*>(lr.pBits)[y * static_cast<UINT>(lr.Pitch) + x]);
                copy->UnlockRect();
            }
        }
        if (copy != nullptr)
            copy->Release();
        if (back != nullptr)
            back->Release();
        return out;
    }
} // namespace

int main()
{
    const HWND window = ::CreateWindowA("STATIC", "test", WS_POPUP, 0, 0, kSize, kSize, nullptr, nullptr, nullptr, nullptr);
    IDirect3D8* d3d   = ::Direct3DCreate8(D3D_SDK_VERSION);
    D3DDISPLAYMODE mode{};
    IDirect3DDevice8* device = nullptr;
    if (d3d != nullptr && SUCCEEDED(d3d->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode)))
    {
        D3DPRESENT_PARAMETERS pp{};
        pp.Windowed         = TRUE;
        pp.SwapEffect       = D3DSWAPEFFECT_COPY;
        pp.BackBufferFormat = D3DFMT_X8R8G8B8;
        pp.BackBufferWidth = pp.BackBufferHeight = kSize;
        pp.hDeviceWindow                         = window;
        if (FAILED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &device)))
            device = nullptr;
    }
    ID3DXSprite* sprite = nullptr;
    if (device == nullptr || FAILED(::D3DXCreateSprite(device, &sprite)))
    {
        std::printf("SKIP  no Direct3D 8 device here\n");
        return 77;
    }
    IDirect3DTexture8* tex[2] = {MakeSpot(device, 32, 1.0f), MakeSpot(device, 16, 4.0f)};

    // As many as 60 pyreflies make, motes and then dots, at the sizes and strengths they have
    std::mt19937 rng{7};
    auto pick = [&](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); };
    std::vector<Picture> pictures;
    for (int i = 0; i < 5040; ++i)
    {
        const int which  = i < 4980 ? 0 : 1;
        const float size = which == 0 ? pick(3.0f, 58.0f) : pick(1.0f, 4.0f);
        pictures.push_back({which, pick(-20.0f, kSize + 0.0f), pick(-20.0f, kSize + 0.0f), size, size,
            D3DCOLOR_ARGB(static_cast<int>(pick(1.0f, which == 0 ? 40.0f : 200.0f)), rng() & 255u, rng() & 255u, rng() & 255u)});
    }

    auto spriteDraw = [&](const Picture& p) {
        D3DSURFACE_DESC d{};
        tex[p.tex]->GetLevelDesc(0, &d);
        const RECT rect{0, 0, static_cast<LONG>(d.Width), static_cast<LONG>(d.Height)};
        const D3DXVECTOR2 scale(p.w / static_cast<float>(d.Width), p.h / static_cast<float>(d.Height)), pos(p.x, p.y);
        sprite->Draw(tex[p.tex], &rect, &scale, nullptr, 0.0f, &pos, p.color);
    };
    const Picture under{0, 40.0f, 40.0f, 400.0f, 300.0f, 0xFF4080C0u}, over{0, 100.0f, 200.0f, 300.0f, 200.0f, 0xA0FFC040u};
    int draws = 0;
    QuadBatch batch;
    auto scene = [&](bool batched, bool drawUnder) {
        device->Clear(0, nullptr, D3DCLEAR_TARGET, 0xFF203040u, 1.0f, 0);
        device->BeginScene();
        sprite->Begin();
        if (drawUnder)
            spriteDraw(under);
        if (!batched)
            for (const auto& p : pictures)
                spriteDraw(p);
        else
        {
            draws = 0;
            for (int t = 0; t < 2; ++t)
            {
                batch.Clear();
                for (const auto& p : pictures)
                    if (p.tex == t)
                        batch.Add(p.x, p.y, p.w, p.h, p.color);
                draws += batch.Draw(device, tex[t]);
            }
        }
        spriteDraw(over); // the dock, drawn by the sprite right after
        sprite->End();
        device->EndScene();
        return Pixels(device);
    };

    for (const bool drawUnder : {true, false})
    {
        const auto want = scene(false, drawUnder), got = scene(true, drawUnder);
        size_t differ = 0;
        int most      = 0;
        for (size_t i = 0; i < want.size() && i < got.size(); ++i)
        {
            const int d = std::abs(want[i] - got[i]);
            differ += d != 0 ? 1u : 0u;
            most = std::max(most, d);
        }
        size_t blank = 0;
        for (size_t i = 0; i + 2 < want.size(); i += 3)
            blank += want[i] == 0x40 && want[i + 1] == 0x30 && want[i + 2] == 0x20 ? 1u : 0u;
        std::printf("      %zu of %zu colour values differ, by %d at most; %zu pixels left blank\n", differ, want.size(), most, blank);
        Check(want.size() == kSize * kSize * 3 && got.size() == want.size() && blank < kSize * kSize / 4, "both pictures were drawn");
        // The card rounds a triangle list and a fan apart now and then, by 1 or 2 of 255. A wrong half pixel is 113.
        Check(most <= 2 && differ < want.size() / 1000, drawUnder ? "same pixels as the sprite's own draws" : "same pixels with nothing drawn before the batch");
    }
    std::printf("      %zu pictures in %d draw calls\n", pictures.size(), draws);
    Check(draws == 2, "one draw call per texture");

    // More than one draw's worth of 16-bit indices is split, not dropped
    batch.Clear();
    for (size_t i = 0; i < QuadBatch::kMaxPerDraw + 1; ++i)
        batch.Add(0.0f, 0.0f, 1.0f, 1.0f, 0xFFFFFFFFu);
    batch.Add(0.0f, 0.0f, 0.0f, 5.0f, 0xFFFFFFFFu);
    device->BeginScene();
    Check(batch.Quads() == QuadBatch::kMaxPerDraw + 1, "a picture with no width is left out");
    Check(batch.Draw(device, tex[0]) == 2, "too many for one draw: split in two");
    batch.Clear();
    Check(batch.Draw(device, tex[0]) == 0, "nothing to draw: no draw call");
    device->EndScene();

    sprite->Release();
    std::printf(g_failed == 0 ? "All passed\n" : "%d FAILED\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
