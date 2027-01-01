/**
 * Farplane UI - nameplate text as textures (see platetext.hpp).
 */
#include "platetext.hpp"
#include "gamecode.hpp"
#include "lockbits.hpp"
#include "pearlart.hpp"
#include "theme.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <vector>

namespace farplaneui
{
    namespace
    {
        // Outline: the glyphs stamped at every offset within this many pixels, at this opacity.
        constexpr int kOutlinePx        = 2;
        constexpr float kOutlineOpacity = 0.85f;
        // Between Classic's letters, in pixels at kNamePx: the game's names are this wide for their height.
        constexpr int kClassicGap       = 8;
        constexpr int kOutlineReach2    = kOutlinePx * kOutlinePx + 1; // a round disc, no square corners

        struct FaceFile
        {
            const char* file;
            const char* face; // the font's legacy family name (name table id 1), which GDI matches
        };
        constexpr FaceFile kFaces[2] = {{"Inter-SemiBold.ttf", "Inter SemiBold"}, {"Oxanium-SemiBold.ttf", "Oxanium SemiBold"}};
        constexpr const char* kFontDirs[] = {"ember_dock\\fonts\\", "fonts\\"};

        auto NextPow2(int v) -> UINT
        {
            UINT p = 1;
            while (p < static_cast<UINT>(v))
                p <<= 1;
            return p;
        }

        // The green channel of a GDI-drawn 32-bit DIB (white text on black): glyph coverage per pixel.
        void Coverage(const void* bits, int w, int h, std::vector<uint8_t>& out)
        {
            out.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
            const auto* px = static_cast<const uint32_t*>(bits);
            for (size_t i = 0; i < out.size(); ++i)
                out[i] = static_cast<uint8_t>((px[i] >> 8) & 0xFFu);
        }

        // Takes the blank columns off both sides of the two pictures, but one: scaled down, the edge still fades out.
        // Returns the width left.
        auto TrimSides(int w, int h, std::vector<uint8_t>& fill, std::vector<uint8_t>& outline) -> int
        {
            const auto blank = [&](int x) {
                for (int y = 0; y < h; ++y)
                    if (outline[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] != 0)
                        return false;
                return true;
            };
            int from = 0, to = w; // the columns kept: [from, to)
            while (from + 1 < to && blank(from) && blank(from + 1))
                ++from;
            while (to - 1 > from && blank(to - 1) && blank(to - 2))
                --to;
            const int left = to - from;
            for (std::vector<uint8_t>* p : {&fill, &outline})
            {
                std::vector<uint8_t> kept(static_cast<size_t>(left) * static_cast<size_t>(h));
                for (int y = 0; y < h; ++y)
                    std::memcpy(kept.data() + static_cast<size_t>(y) * static_cast<size_t>(left),
                        p->data() + static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(from), static_cast<size_t>(left));
                p->swap(kept);
            }
            return left;
        }

        constexpr uintmax_t kMostDat = 64u << 20; // the file is under 4 MB; a texture pack's may be larger

        // The game's own name icons, from the data beside its FFXiMain.dll. Size 0 for what can't be read.
        auto ReadGameIcons(void) -> std::array<gameicons::Icon, gameicons::kIcons>
        {
            const gamecode::Image game = gamecode::Game();
            if (!game)
                return {};
            wchar_t path[MAX_PATH]{};
            const DWORD n = ::GetModuleFileNameW(reinterpret_cast<HMODULE>(game.base), path, MAX_PATH);
            if (n == 0 || n >= MAX_PATH)
                return {};
            const auto file = std::filesystem::path(path).parent_path() / gameicons::kFile;
            std::error_code none;
            const auto size = std::filesystem::file_size(file, none);
            if (none || size > kMostDat)
                return {};
            std::vector<uint8_t> dat(static_cast<size_t>(size));
            std::ifstream in(file, std::ios::binary);
            if (!in.read(reinterpret_cast<char*>(dat.data()), static_cast<std::streamsize>(dat.size())))
                return {};
            const auto from = gameicons::From(dat, gameicons::kNameIcons);
            std::array<gameicons::Icon, gameicons::kIcons> icons;
            for (int i = 0; i < gameicons::kIcons; ++i)
                if (const auto icon = gameicons::Find(from, gameicons::kNameIcons, i))
                    icons[static_cast<size_t>(i)] = gameicons::Trim(*icon);
            return icons;
        }
    } // namespace

    void PlateText::Initialize(IDirect3DDevice8* device, const std::string& resourceDir)
    {
        device_      = device;
        resourceDir_ = resourceDir;
    }

    void PlateText::Release(void)
    {
        for (Map* m : {&names_, &levels_, &classics_, &glows_})
        {
            for (auto& [text, img] : *m)
                if (img.tex != nullptr)
                    img.tex->Release();
            m->clear();
        }
        for (size_t i = 0; i < nameicons::kShapes; ++i)
        {
            if (shapes_[i].tex != nullptr)
                shapes_[i].tex->Release();
            shapes_[i]     = {};
            shapeTried_[i] = false;
        }
        for (auto& [rgb, img] : pearls_)
            if (img.tex != nullptr)
                img.tex->Release();
        pearls_.clear();
        for (Image& img : gameImages_)
        {
            if (img.tex != nullptr)
                img.tex->Release();
            img = {};
        }
        for (HFONT* f : {&nameFont_, &levelFont_, &classicFont_})
            if (*f != nullptr)
            {
                ::DeleteObject(*f);
                *f = nullptr;
            }
        for (std::string& path : loadedFiles_)
            if (!path.empty())
            {
                ::RemoveFontResourceExA(path.c_str(), FR_PRIVATE, nullptr);
                path.clear();
            }
        fontsTried_ = false;
        device_     = nullptr;
    }

    auto PlateText::Font(Face face) -> HFONT
    {
        if (!fontsTried_)
        {
            fontsTried_ = true;
            for (size_t i = 0; i < 2; ++i)
            {
                for (const char* dir : kFontDirs)
                {
                    const std::string path = resourceDir_ + dir + kFaces[i].file;
                    if (::GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES && ::AddFontResourceExA(path.c_str(), FR_PRIVATE, nullptr) > 0)
                    {
                        loadedFiles_[i] = path;
                        break;
                    }
                }
                const bool have = !loadedFiles_[i].empty();
                const int px    = i == 0 ? kNamePx : kLevelPx;
                // Without the file, Tahoma Bold: the same face the status timers use, in bold to hold up when scaled down.
                const auto make = [&](BOOL slanted) {
                    return ::CreateFontA(-px, 0, 0, 0, have ? FW_NORMAL : FW_BOLD, slanted, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                        CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, have ? kFaces[i].face : "Tahoma");
                };
                (i == 0 ? nameFont_ : levelFont_) = make(FALSE);
                if (i == 0)
                    classicFont_ = make(TRUE); // the font has no slanted cut: GDI slants it
            }
        }
        return face == Face::Name ? nameFont_ : face == Face::Classic ? classicFont_ : levelFont_;
    }

    auto PlateText::MayBuild(uint32_t frame) -> bool
    {
        if (frame != buildFrame_)
            buildFrame_ = frame, buildSpent_ = 0;
        return buildSpent_ < kBuildSeconds;
    }

    template <typename Fn>
    auto PlateText::Timed(Fn&& build) -> Image
    {
        const auto start = std::chrono::steady_clock::now();
        const Image img  = build();
        buildSpent_ += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        return img;
    }

    auto PlateText::Get(Face face, std::string_view text, uint32_t frame) -> const Image*
    {
        if (device_ == nullptr || text.empty())
            return nullptr;
        Map& m = face == Face::Name ? names_ : face == Face::Classic ? classics_ : levels_;
        auto it = m.find(text);
        if (it == m.end())
        {
            if (!MayBuild(frame))
                return nullptr;
            it = m.emplace(std::string(text), Timed([&] { return Build(face, text); })).first;
        }
        it->second.usedFrame = frame;
        return it->second.tex != nullptr ? &it->second : nullptr;
    }

    auto PlateText::GetGlow(std::string_view text, uint32_t frame) -> const Image*
    {
        if (device_ == nullptr || text.empty())
            return nullptr;
        auto it = glows_.find(text);
        if (it == glows_.end())
        {
            if (!MayBuild(frame))
                return nullptr;
            it = glows_.emplace(std::string(text), Timed([&] { return BuildGlow(text); })).first;
        }
        it->second.usedFrame = frame;
        return it->second.tex != nullptr ? &it->second : nullptr;
    }

    void PlateText::Trim(uint32_t frame)
    {
        for (Map* m : {&names_, &levels_, &classics_, &glows_})
        {
            if (m->size() <= kMaxImages)
                continue;
            for (auto it = m->begin(); it != m->end();)
            {
                if (frame - it->second.usedFrame > kKeepFrames)
                {
                    if (it->second.tex != nullptr)
                        it->second.tex->Release();
                    it = m->erase(it);
                }
                else
                    ++it;
            }
        }
    }

    // GDI draws the text twice into a 32-bit DIB: stamped around a disc for the outline, then once for the glyphs.
    // The texture keeps the glyphs white and the outline black, alpha the union, so a tint colours the glyphs only.
    auto PlateText::Build(Face face, std::string_view text) -> Image
    {
        Image img;
        const HFONT font = Font(face);
        if (font == nullptr)
            return img;
        const int len = static_cast<int>(std::min<size_t>(text.size(), 128));
        HDC dc        = ::CreateCompatibleDC(nullptr);
        if (dc == nullptr)
            return img;
        const HGDIOBJ oldFont = ::SelectObject(dc, font);
        if (face == Face::Classic)
            ::SetTextCharacterExtra(dc, kClassicGap);
        SIZE ext{};
        ::GetTextExtentPoint32A(dc, text.data(), len, &ext);
        const int pad = kOutlinePx + 1;
        const int w = static_cast<int>(ext.cx) + 2 * pad, h = static_cast<int>(ext.cy) + 2 * pad;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize        = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth       = w;
        bi.bmiHeader.biHeight      = -h; // top-down
        bi.bmiHeader.biPlanes      = 1;
        bi.bmiHeader.biBitCount    = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits                 = nullptr;
        HBITMAP bmp                = ext.cx > 0 ? ::CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
        std::vector<uint8_t> outline, fill;
        if (bmp != nullptr && bits != nullptr)
        {
            const HGDIOBJ oldBmp = ::SelectObject(dc, bmp);
            ::SetBkMode(dc, TRANSPARENT);
            ::SetTextColor(dc, RGB(255, 255, 255));
            const size_t bytes = static_cast<size_t>(w) * static_cast<size_t>(h) * 4;
            std::memset(bits, 0, bytes);
            for (int dy = -kOutlinePx; dy <= kOutlinePx; ++dy)
                for (int dx = -kOutlinePx; dx <= kOutlinePx; ++dx)
                    if (dx * dx + dy * dy <= kOutlineReach2)
                        ::TextOutA(dc, pad + dx, pad + dy, text.data(), len);
            ::GdiFlush();
            Coverage(bits, w, h, outline);
            std::memset(bits, 0, bytes);
            ::TextOutA(dc, pad, pad, text.data(), len);
            ::GdiFlush();
            Coverage(bits, w, h, fill);
            ::SelectObject(dc, oldBmp);
        }
        if (bmp != nullptr)
            ::DeleteObject(bmp);
        ::SelectObject(dc, oldFont);
        ::DeleteDC(dc);
        if (fill.empty())
            return img;
        // Slanted and spaced letters leave blank columns, more behind than in front: without them the picture's middle is
        // the name's.
        const int inked = face == Face::Classic ? TrimSides(w, h, fill, outline) : w;
        return Upload(inked, h, fill, outline);
    }

    auto PlateText::Upload(int w, int h, const std::vector<uint8_t>& fill, const std::vector<uint8_t>& outline) -> Image
    {
        return Upload(w, h, [&](int x, int y) {
            const size_t i = static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x);
            const float f  = static_cast<float>(fill[i]) / 255.0f;
            const float a  = std::max(f, static_cast<float>(outline[i]) / 255.0f * kOutlineOpacity);
            // Straight alpha: the colour is the share of the pixel that is glyph (white) rather than outline (black).
            const float c = a > 0.0f ? std::min(1.0f, f / a) : 0.0f;
            return Rgba{c, c, c, a};
        });
    }

    template <typename Fn>
    auto PlateText::Upload(int w, int h, Fn&& pixel) -> Image
    {
        Image img;
        const UINT tw = NextPow2(w), th = NextPow2(h);
        IDirect3DTexture8* tex = nullptr;
        if (FAILED(device_->CreateTexture(tw, th, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex)) || tex == nullptr)
            return img;
        D3DLOCKED_RECT lr{};
        uint8_t* const texBits = LockBits(tex, lr);
        if (texBits == nullptr)
        {
            tex->Release();
            return img;
        }
        for (UINT y = 0; y < th; ++y)
        {
            auto* row = reinterpret_cast<uint32_t*>(texBits + static_cast<size_t>(y) * static_cast<size_t>(lr.Pitch));
            for (UINT x = 0; x < tw; ++x)
            {
                if (x >= static_cast<UINT>(w) || y >= static_cast<UINT>(h))
                {
                    row[x] = 0;
                    continue;
                }
                const Rgba c    = pixel(static_cast<int>(x), static_cast<int>(y));
                const auto part = [](float v) { return static_cast<uint32_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
                row[x]          = (part(c.a) << 24) | (part(c.r) << 16) | (part(c.g) << 8) | part(c.b);
            }
        }
        tex->UnlockRect(0);
        img.tex = tex;
        img.w   = static_cast<float>(w);
        img.h   = static_cast<float>(h);
        img.u1  = static_cast<float>(w) / static_cast<float>(tw);
        img.v1  = static_cast<float>(h) / static_cast<float>(th);
        return img;
    }

    auto PlateText::GameIcon(int sheet) -> const gameicons::Icon&
    {
        if (!gameIconsRead_)
        {
            gameIconsRead_ = true;
            gameIcons_     = ReadGameIcons();
        }
        return gameIcons_[static_cast<size_t>(sheet)];
    }

    auto PlateText::GetGameIcon(int sheet) -> const Image*
    {
        if (device_ == nullptr || sheet < 0 || sheet >= gameicons::kIcons)
            return nullptr;
        Image& img = gameImages_[static_cast<size_t>(sheet)];
        if (const gameicons::Icon& icon = GameIcon(sheet); img.tex == nullptr && icon.size > 0)
            img = Upload(icon.size, icon.size, [&icon](int x, int y) {
                const uint8_t* p = icon.At(x, y);
                return Rgba{gameicons::Bright(p[0]), gameicons::Bright(p[1]), gameicons::Bright(p[2]), static_cast<float>(p[3]) / 255.0f};
            });
        return img.tex != nullptr ? &img : nullptr;
    }

    auto PlateText::GetPearl(uint32_t rgb, uint32_t frame) -> const Image*
    {
        if (device_ == nullptr)
            return nullptr;
        auto it = pearls_.find(rgb);
        if (it == pearls_.end())
        {
            if (!MayBuild(frame))
                return nullptr;
            const gameicons::Icon& game = GameIcon(nameicons::Of(nameicons::kPearl)->sheet);
            it = pearls_.emplace(rgb, Timed([&] {
                if (game.size > 0)
                    return Upload(game.size, game.size, [&game, rgb](int x, int y) {
                        const uint8_t* p = game.At(x, y);
                        return Rgba{gameicons::Tint(p[0], rgb, 0), gameicons::Tint(p[1], rgb, 1), gameicons::Tint(p[2], rgb, 2), static_cast<float>(p[3]) / 255.0f};
                    });
                return Upload(kPearlPx, kPearlPx, [rgb](int x, int y) {
                    const pearlart::Color c = pearlart::Pixel(x, y, kPearlPx, rgb);
                    return Rgba{c.r, c.g, c.b, c.a};
                });
            })).first;
        }
        return it->second.tex != nullptr ? &it->second : nullptr;
    }

    auto PlateText::GetShape(nameicons::Shape shape) -> const Image*
    {
        const auto i = static_cast<size_t>(shape);
        if (device_ == nullptr || i >= nameicons::kShapes)
            return nullptr;
        if (!shapeTried_[i])
        {
            shapeTried_[i] = true;
            shapes_[i]     = BuildShape(shape);
        }
        return shapes_[i].tex != nullptr ? &shapes_[i] : nullptr;
    }

    // Each pixel is the share of its kSub x kSub points inside the shape; the outline is the shape grown by kOutlinePx.
    auto PlateText::BuildShape(nameicons::Shape shape) -> Image
    {
        constexpr int kSub = 4;
        constexpr float kHalf = static_cast<float>(kIconPx) * 0.5f, kInner = kHalf - static_cast<float>(kOutlinePx);
        const auto n = static_cast<size_t>(kIconPx) * kIconPx;
        std::vector<uint8_t> fill(n, 0), outline(n, 0);
        for (int y = 0; y < kIconPx; ++y)
            for (int x = 0; x < kIconPx; ++x)
            {
                int in = 0;
                for (int s = 0; s < kSub * kSub; ++s)
                {
                    const float px = static_cast<float>(x) + (static_cast<float>(s % kSub) + 0.5f) / kSub;
                    const float py = static_cast<float>(y) + (static_cast<float>(s / kSub) + 0.5f) / kSub;
                    in += nameicons::Covers(shape, (px - kHalf) / kInner, (py - kHalf) / kInner) ? 1 : 0;
                }
                fill[static_cast<size_t>(y) * kIconPx + static_cast<size_t>(x)] = static_cast<uint8_t>(in * 255 / (kSub * kSub));
            }
        for (int y = 0; y < kIconPx; ++y)
            for (int x = 0; x < kIconPx; ++x)
                for (int dy = -kOutlinePx; dy <= kOutlinePx; ++dy)
                    for (int dx = -kOutlinePx; dx <= kOutlinePx; ++dx)
                        if (const int ox = x + dx, oy = y + dy; dx * dx + dy * dy <= kOutlineReach2 && ox >= 0 && oy >= 0 && ox < kIconPx && oy < kIconPx)
                        {
                            uint8_t& o = outline[static_cast<size_t>(y) * kIconPx + static_cast<size_t>(x)];
                            o          = std::max(o, fill[static_cast<size_t>(oy) * kIconPx + static_cast<size_t>(ox)]);
                        }
        return Upload(kIconPx, kIconPx, fill, outline);
    }

    // The name's glyphs (no outline) with a margin of 3 sigma, blurred by a separable gaussian of sigma 0.32 x the glyph
    // height: white, alpha the blurred coverage (boosted a little so the soft edge carries). ox / oy put it on the name.
    auto PlateText::BuildGlow(std::string_view text) -> Image
    {
        Image img;
        const HFONT font = Font(Face::Name);
        if (font == nullptr)
            return img;
        const float sigma = 0.32f * static_cast<float>(kNamePx);
        const int margin  = static_cast<int>(std::ceil(3.0f * sigma));
        const int len     = static_cast<int>(std::min<size_t>(text.size(), 128));
        HDC dc            = ::CreateCompatibleDC(nullptr);
        if (dc == nullptr)
            return img;
        const HGDIOBJ oldFont = ::SelectObject(dc, font);
        SIZE ext{};
        ::GetTextExtentPoint32A(dc, text.data(), len, &ext);
        const int w = static_cast<int>(ext.cx) + 2 * margin, h = static_cast<int>(ext.cy) + 2 * margin;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize        = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth       = w;
        bi.bmiHeader.biHeight      = -h;
        bi.bmiHeader.biPlanes      = 1;
        bi.bmiHeader.biBitCount    = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits                 = nullptr;
        HBITMAP bmp                = ext.cx > 0 ? ::CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
        std::vector<uint8_t> cov;
        if (bmp != nullptr && bits != nullptr)
        {
            const HGDIOBJ oldBmp = ::SelectObject(dc, bmp);
            ::SetBkMode(dc, TRANSPARENT);
            ::SetTextColor(dc, RGB(255, 255, 255));
            std::memset(bits, 0, static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
            ::TextOutA(dc, margin, margin, text.data(), len);
            ::GdiFlush();
            Coverage(bits, w, h, cov);
            ::SelectObject(dc, oldBmp);
        }
        if (bmp != nullptr)
            ::DeleteObject(bmp);
        ::SelectObject(dc, oldFont);
        ::DeleteDC(dc);
        if (cov.empty())
            return img;

        // Separable gaussian, kernel radius = margin.
        std::vector<float> kernel(static_cast<size_t>(margin) * 2 + 1);
        float sum = 0.0f;
        for (int i = -margin; i <= margin; ++i)
            sum += kernel[static_cast<size_t>(i + margin)] = std::exp(-0.5f * static_cast<float>(i * i) / (sigma * sigma));
        for (float& v : kernel)
            v /= sum;
        const size_t n = static_cast<size_t>(w) * static_cast<size_t>(h);
        std::vector<float> a(n), b(n, 0.0f);
        for (size_t i = 0; i < n; ++i)
            a[i] = static_cast<float>(cov[i]) / 255.0f;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                float v = 0.0f;
                for (int i = -margin; i <= margin; ++i)
                {
                    const int xx = x + i;
                    if (xx >= 0 && xx < w)
                        v += a[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(xx)] * kernel[static_cast<size_t>(i + margin)];
                }
                b[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] = v;
            }
        for (int x = 0; x < w; ++x)
            for (int y = 0; y < h; ++y)
            {
                float v = 0.0f;
                for (int i = -margin; i <= margin; ++i)
                {
                    const int yy = y + i;
                    if (yy >= 0 && yy < h)
                        v += b[static_cast<size_t>(yy) * static_cast<size_t>(w) + static_cast<size_t>(x)] * kernel[static_cast<size_t>(i + margin)];
                }
                a[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] = v;
            }

        const UINT tw = NextPow2(w), th = NextPow2(h);
        IDirect3DTexture8* tex = nullptr;
        if (FAILED(device_->CreateTexture(tw, th, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex)) || tex == nullptr)
            return img;
        D3DLOCKED_RECT lr{};
        uint8_t* const texBits = LockBits(tex, lr);
        if (texBits == nullptr)
        {
            tex->Release();
            return img;
        }
        for (UINT y = 0; y < th; ++y)
        {
            auto* row = reinterpret_cast<uint32_t*>(texBits + static_cast<size_t>(y) * static_cast<size_t>(lr.Pitch));
            for (UINT x = 0; x < tw; ++x)
            {
                float v = 0.0f;
                if (x < static_cast<UINT>(w) && y < static_cast<UINT>(h))
                    v = std::min(1.0f, a[static_cast<size_t>(y) * static_cast<size_t>(w) + x] * 2.2f);
                row[x] = (static_cast<uint32_t>(v * 255.0f + 0.5f) << 24) | 0x00FFFFFFu;
            }
        }
        tex->UnlockRect(0);
        const int namePad = kOutlinePx + 1; // Build()'s margin
        img.tex = tex;
        img.w   = static_cast<float>(w);
        img.h   = static_cast<float>(h);
        img.u1  = static_cast<float>(w) / static_cast<float>(tw);
        img.v1  = static_cast<float>(h) / static_cast<float>(th);
        img.ox  = static_cast<float>(namePad - margin);
        img.oy  = static_cast<float>(namePad - margin);
        return img;
    }
} // namespace farplaneui
