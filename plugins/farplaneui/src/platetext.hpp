/**
 * Farplane UI - nameplate text as textures (platetext.cpp).
 *
 * Nameplates draw in the under-UI sprite pass (Mask::overlay_), which takes textured quads, not text. Each distinct
 * string is drawn once with GDI into a texture: white glyphs over a dark outline, so a sprite's colour tints the glyphs
 * and leaves the outline dark. Faces are the dock's Inter SemiBold (names) and Oxanium SemiBold (levels), loaded
 * privately from the resource fonts folder; Tahoma Bold if those files are missing.
 *
 * Ember Glow: a name can also have a glow texture, the glyphs' coverage blurred (gaussian, sigma 0.32 x the glyph
 * height), white, drawn under the name and tinted with the glow colour. Its margin is wider, so it records where its
 * top-left sits against the name texture's (ox, oy, in texels).
 */
#ifndef FARPLANEUI_PLATETEXT_HPP_INCLUDED
#define FARPLANEUI_PLATETEXT_HPP_INCLUDED
#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Ashita.h"
#include "gameicons.hpp"
#include "nameicons.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace farplaneui
{
    class PlateText
    {
    public:
        enum class Face : uint8_t
        {
            Name,
            Level,
            Classic, // Name's font slanted and widely spaced, like the game's own names (lettering.hpp)
        };
        // tex covers [0,u1] x [0,v1]; w, h are the text's size in texels, drawn at 1:1 for a scale of 1.
        struct Image
        {
            IDirect3DTexture8* tex{nullptr};
            float w{0}, h{0}, u1{1}, v1{1};
            float ox{0}, oy{0}; // glow textures: top-left against the matching name texture's top-left, in texels
            uint32_t usedFrame{0};
        };
        // Glyph heights the textures are drawn at; plates scale them down.
        static constexpr int kNamePx = 30, kLevelPx = 24, kIconPx = 32, kPearlPx = 40;

        PlateText(void) = default;
        PlateText(const PlateText&)            = delete;
        PlateText& operator=(const PlateText&) = delete;
        ~PlateText(void) { Release(); }

        // resourceDir ends with a backslash (Context::resourceDir).
        void Initialize(IDirect3DDevice8* device, const std::string& resourceDir);
        void Release(void);
        // The texture for text in face, built on first use (nullptr if it cannot be built, or not in this frame any more:
        // see kBuildSeconds). frame marks it used.
        auto Get(Face face, std::string_view text, uint32_t frame) -> const Image*;
        // The glow under a Face::Name text (nullptr if it cannot be built).
        auto GetGlow(std::string_view text, uint32_t frame) -> const Image*;
        // A name icon's shape, kIconPx square with its outline; nullptr if it cannot be built. Kept until Release.
        auto GetShape(nameicons::Shape shape) -> const Image*;
        // The game's own picture for a name icon (nameicons::Icon::sheet); nullptr when its files can't be read. Kept until Release.
        auto GetGameIcon(int sheet) -> const Image*;
        // A linkshell's pearl in its colour, 0xRRGGBB, square: the game's own (gameicons.hpp), or ours (pearlart.hpp) when its
        // files can't be read. nullptr as Get. Kept until Release.
        auto GetPearl(uint32_t rgb, uint32_t frame) -> const Image*;
        // Past kMaxImages, drops textures not used in the last kKeepFrames frames.
        void Trim(uint32_t frame);

    private:
        static constexpr size_t kMaxImages     = 256;
        static constexpr uint32_t kKeepFrames = 600;
        // A frame starts no new texture once it has spent this long on them, so a crowd coming into view doesn't stall it.
        static constexpr double kBuildSeconds = 0.002;
        auto MayBuild(uint32_t frame) -> bool;
        template <typename Fn>
        auto Timed(Fn&& build) -> Image;
        struct SvHash
        {
            using is_transparent = void;
            auto operator()(std::string_view s) const noexcept -> size_t { return std::hash<std::string_view>{}(s); }
        };
        using Map = std::unordered_map<std::string, Image, SvHash, std::equal_to<>>;

        auto Build(Face face, std::string_view text) -> Image;
        auto BuildGlow(std::string_view text) -> Image;
        auto BuildShape(nameicons::Shape shape) -> Image;
        // Glyphs white and outline black, both as coverage per pixel, w x h.
        auto Upload(int w, int h, const std::vector<uint8_t>& fill, const std::vector<uint8_t>& outline) -> Image;
        template <typename Fn>
        auto Upload(int w, int h, Fn&& pixel) -> Image; // pixel(x, y) gives an Rgba, straight alpha
        auto Font(Face face) -> HFONT;

        IDirect3DDevice8* device_{nullptr};
        std::string resourceDir_;
        Map names_, levels_, classics_, glows_;
        uint32_t buildFrame_{0};
        double buildSpent_{0};
        Image shapes_[nameicons::kShapes]{};
        std::unordered_map<uint32_t, Image> pearls_; // by colour
        // The game's name icons, read once; size 0: not there.
        auto GameIcon(int sheet) -> const gameicons::Icon&;
        std::array<gameicons::Icon, gameicons::kIcons> gameIcons_;
        std::array<Image, gameicons::kIcons> gameImages_{};
        bool gameIconsRead_{false};
        bool shapeTried_[nameicons::kShapes]{};
        HFONT nameFont_{nullptr}, levelFont_{nullptr}, classicFont_{nullptr};
        std::string loadedFiles_[2];
        bool fontsTried_{false};
    };
} // namespace farplaneui

#endif
