#pragma once
// Many small pictures cut from a few textures, sent to Direct3D together: one draw per texture however many there are.
// ID3DXSprite makes a draw call per picture, and each one passes through every plugin's draw hooks. 60 pyreflies are
// 5,040 pictures, which took 5 ms of every frame.
#include "Ashita.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace farplaneui
{
    class QuadBatch
    {
    public:
        struct Vertex
        {
            float x, y, z, rhw;
            D3DCOLOR color;
            float u, v;
        };
        static constexpr DWORD kFvf          = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;
        static constexpr size_t kMaxPerDraw  = 65536 / 4; // 16-bit indices

        void Clear(void) { vertices_.clear(); } // keeps the memory for the next frame

        // One whole texture at x,y, w by h pixels.
        void Add(float x, float y, float w, float h, D3DCOLOR color)
        {
            if (w <= 0.0f || h <= 0.0f)
                return;
            const float l = x - 0.5f, t = y - 0.5f, r = (x + w) - 0.5f, b = (y + h) - 0.5f; // as ID3DXSprite: half a pixel off
            vertices_.push_back({l, t, 0.0f, 1.0f, color, 0.0f, 0.0f});
            vertices_.push_back({l, b, 0.0f, 1.0f, color, 0.0f, 1.0f});
            vertices_.push_back({r, b, 0.0f, 1.0f, color, 1.0f, 1.0f});
            vertices_.push_back({r, t, 0.0f, 1.0f, color, 1.0f, 0.0f});
        }

        auto Quads(void) const -> size_t { return vertices_.size() / 4; }

        // Draws them in the order they were added; returns the draw calls made. Call between ID3DXSprite's Begin and
        // End: it uses the states Begin set, and the sprite's own draws can follow.
        auto Draw(IDirect3DDevice8* device, IDirect3DTexture8* tex) -> int
        {
            const size_t quads = Quads();
            if (device == nullptr || tex == nullptr || quads == 0)
                return 0;
            while (indices_.size() < std::min(quads, kMaxPerDraw) * 6)
            {
                const auto at = static_cast<uint16_t>(indices_.size() / 6 * 4);
                for (const int corner : {0, 1, 2, 0, 2, 3})
                    indices_.push_back(static_cast<uint16_t>(at + corner));
            }

            IDirect3DBaseTexture8* before = nullptr;
            device->GetTexture(0, &before);
            device->SetVertexShader(kFvf);
            device->SetTexture(0, tex);
            int draws = 0;
            for (size_t first = 0; first < quads; first += kMaxPerDraw, ++draws)
            {
                const auto n = static_cast<UINT>(std::min(quads - first, kMaxPerDraw));
                device->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, n * 4, n * 2, indices_.data(), D3DFMT_INDEX16,
                    vertices_.data() + first * 4, sizeof(Vertex));
            }

            device->SetTexture(0, before);
            if (before != nullptr)
                before->Release();
            return draws;
        }

    private:
        std::vector<Vertex> vertices_;
        std::vector<uint16_t> indices_;
    };
} // namespace farplaneui
