/**
 * Farplane UI - nameplates. Every name the game would draw (yours, players', NPCs', pets') is drawn here instead, in the
 * game's own colour, with its icons as ours beside it (nameicons.hpp). Monsters in range get a fuller label: the name is in the aggro colour
 * (aggrocolor.hpp: red will attack you, green won't, orange / gold an NM that will / won't, purple a placeholder,
 * grey not in our data), the line under it the level range from the zone's mob data, with one mark for true sight
 * (or, failing that, links). The current target's plate is a little larger and brighter.
 *
 * Placement: the entity's position plus a head height, through the captured camera (the projection combat text uses),
 * raised above where the game writes its own name if that couldn't be hidden. Far plates shrink and fade. With the 3D scene hook up (the one the target ring and quest pins use), each plate is laid out in
 * screen pixels as before and then placed in the world facing the camera (platebillboard.hpp), so the scene's depth
 * test hides it behind walls and floors, as the quest pins are. Without the hook the quads go to the under-UI pass the
 * status icons use (Context::underUi). Either way game menus and the macro bar cover them, one frame behind the camera.
 *
 * Text is drawn into cached textures (platetext.hpp), so a frame of plates is a few sprite quads each and no text
 * layout. Monsters come from the shared 200 ms monster scan, at most kMaxPlates, the nearest; the other names from the
 * game's own calls to draw them (gamenames.hpp), which is what keeps them to those the game would show.
 */
#include "common.hpp"
#include "gamenames.hpp"
#include "../ember.hpp"
#include "../ember_glow.h"
#include "../platebillboard.hpp"
#include "../lettering.hpp"
#include "../nameicons.hpp"
#include "../rendered.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <cstdio>

namespace farplaneui
{
    namespace
    {
        constexpr size_t kMaxPlates = 60; // monsters by our own scan; the game's own names come on top
        constexpr float kMinRange = 5.0f, kMaxRange = 50.0f, kOldRange = 30.0f;
        constexpr float kMinScale = 0.5f, kMaxScale = 2.0f;
        // Sizes at 1080p and a scale of 1.
        constexpr float kNamePx = 16.0f, kLevelPx = 12.0f, kMarkGap = 3.0f;
        constexpr float kLineStep = 0.82f; // of the level line's height: the textures carry their outline padding
        // In the 3D scene a plate stands at the head's own depth, as the game's names do. It used to stand 1.5 yalms nearer
        // the camera, which in a fight put the monster's plate in front of whoever was fighting it.
        constexpr float kPlatePull = 0.0f;
        auto Argb(const Rgba& c) -> DWORD
        {
            auto b = [](float v) { return static_cast<DWORD>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
            return (b(c.a) << 24) | (b(c.r) << 16) | (b(c.g) << 8) | b(c.b);
        }
        // The game writes its name just over the head; ours sits above that, or in its place when it is hidden.
        constexpr float kLiftOverGameName = 24.0f, kLiftAlone = 6.0f;
        // Fade with distance: full size and opacity near, kFarScale / kFarAlpha at the range edge; the fade starts at
        // kFadeFrom of the range.
        constexpr float kFarScale = 0.55f, kFarAlpha = 0.3f, kFadeFrom = 0.6f;
        constexpr float kTargetScale = 1.15f, kTargetBrighten = 0.25f;
        constexpr uint32_t kLevelColor = 0xe8c27aff;
        // Ember Glow colour overrides, in the ini as glowColor_<key> = rrggbb or default.
        constexpr const char* kGlowColorKeys[6] = {"attacks", "nm", "party", "other", "sub", "ph"};
        auto ParseHex(const std::string& s, uint32_t& out) -> bool
        {
            std::string h = s;
            if (!h.empty() && h[0] == '#')
                h.erase(0, 1);
            if (h.size() != 6 || h.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
                return false;
            out = static_cast<uint32_t>(std::strtoul(h.c_str(), nullptr, 16));
            return true;
        }

        auto Brighten(const Rgba& c, float k) -> Rgba
        {
            return Rgba{c.r + (1.0f - c.r) * k, c.g + (1.0f - c.g) * k, c.b + (1.0f - c.b) * k, c.a};
        }
        // Head height in yalms: monsters by their model size, as combat text places its numbers.
        auto HeadHeight(host::Entity* ent, uint16_t i) -> float
        {
            return std::clamp(ent->GetModelSize(i) * 1.1f, 1.6f, 7.0f);
        }
        // A colour as the game draws it: 0x80 is full brightness, and solid (less on someone fading out or invisible).
        auto GameColor(uint32_t argb) -> Rgba
        {
            const auto part = [argb](int shift) { return std::min(1.0f, static_cast<float>((argb >> shift) & 0xFF) / 128.0f); };
            return Rgba{part(16), part(8), part(0), part(24)};
        }
        auto NowS(void) -> double
        {
            using namespace std::chrono;
            return duration<double>(steady_clock::now().time_since_epoch()).count();
        }
        // The game's current target (the sub-target while one is being picked), 0 when none.
        auto TargetIndex(host::Core* core) -> uint32_t
        {
            auto* tgt = core->GetMemoryManager()->GetTarget();
            return tgt != nullptr ? tgt->GetTargetIndex(tgt->GetIsSubTargetActive() != 0 ? 1u : 0u) : 0u;
        }
    } // namespace

    void NameplateModule::Direct3DInit(Context& ctx)
    {
        text_.Initialize(ctx.device, ctx.resourceDir);
    }

    void NameplateModule::Release(void)
    {
        gamenames::Remove();
        text_.Release();
        hideFailed_ = false;
    }

    void NameplateModule::Load(host::Config* cfg, const char* alias)
    {
        constexpr const char* S = "nameplates";
        showChosen_ = cfg->GetBool(alias, S, "showChosen", false);
        show_       = showChosen_ ? cfg->GetBool(alias, S, "show", show_) : true;
        rangeChosen_ = cfg->GetBool(alias, S, "rangeChosen", false);
        range_       = std::clamp(cfg->GetFloat(alias, S, "range", range_), kMinRange, kMaxRange);
        if (!rangeChosen_ && range_ == kOldRange)
            range_ = kMaxRange;
        scale_    = std::clamp(cfg->GetFloat(alias, S, "scale", scale_), kMinScale, kMaxScale);
        fade_     = cfg->GetBool(alias, S, "fade", fade_);
        hideGame_ = cfg->GetBool(alias, S, "hideGame", hideGame_);
        letters_  = lettering::FromInt(cfg->GetInt32(alias, S, "lettering", static_cast<int>(letters_)));
        glow_        = cfg->GetBool(alias, S, "glow", glow_);
        glowWho_     = std::clamp(cfg->GetInt32(alias, S, "glowWho", glowWho_), 0, 2);
        glowWidth_   = std::clamp(cfg->GetFloat(alias, S, "glowWidth", glowWidth_), 1.0f, 4.0f);
        glowBloom_   = cfg->GetBool(alias, S, "glowBloom", glowBloom_);
        glowQuality_ = std::clamp(cfg->GetInt32(alias, S, "glowQuality", glowQuality_), 0, 2);
        glowAlpha_   = std::clamp(cfg->GetFloat(alias, S, "glowAlpha", glowAlpha_), 20.0f, 100.0f);
        glowRange_   = std::clamp(cfg->GetFloat(alias, S, "glowRange", glowRange_), 5.0f, 50.0f);
        glowText_    = std::clamp(cfg->GetFloat(alias, S, "glowText", glowText_), 0.0f, 100.0f);
        for (int k = 0; k < 6; ++k)
        {
            const char* v = cfg->GetString(alias, S, (std::string("glowColor_") + kGlowColorKeys[k]).c_str());
            uint32_t rgb  = 0;
            glowColor_[k] = v != nullptr && ParseHex(v, rgb) ? static_cast<int32_t>(rgb) : -1;
        }
    }
    void NameplateModule::Save(host::Config* cfg, const char* alias) const
    {
        constexpr const char* S = "nameplates";
        ui::SetB(cfg, alias, S, "show", show_);
        ui::SetB(cfg, alias, S, "showChosen", showChosen_);
        ui::SetB(cfg, alias, S, "rangeChosen", rangeChosen_);
        ui::SetF(cfg, alias, S, "range", range_);
        ui::SetF(cfg, alias, S, "scale", scale_);
        ui::SetB(cfg, alias, S, "fade", fade_);
        ui::SetB(cfg, alias, S, "hideGame", hideGame_);
        ui::SetI(cfg, alias, S, "lettering", static_cast<int>(letters_));
        ui::SetB(cfg, alias, S, "glow", glow_);
        ui::SetI(cfg, alias, S, "glowWho", glowWho_);
        ui::SetF(cfg, alias, S, "glowWidth", glowWidth_);
        ui::SetB(cfg, alias, S, "glowBloom", glowBloom_);
        ui::SetI(cfg, alias, S, "glowQuality", glowQuality_);
        ui::SetF(cfg, alias, S, "glowAlpha", glowAlpha_);
        ui::SetF(cfg, alias, S, "glowRange", glowRange_);
        ui::SetF(cfg, alias, S, "glowText", glowText_);
        for (int k = 0; k < 6; ++k)
        {
            char hex[8]{};
            if (glowColor_[k] >= 0)
                ::sprintf_s(hex, "%06x", static_cast<unsigned>(glowColor_[k]));
            cfg->SetValue(alias, S, (std::string("glowColor_") + kGlowColorKeys[k]).c_str(), glowColor_[k] >= 0 ? hex : "default");
        }
    }

    // The game draws names before Present. Clearing here and listing again in Render means a frame whose Render is
    // skipped (a cutscene, a zone) shows every game name.
    void NameplateModule::Frame(Context& ctx)
    {
        gamenames::Take(asked_);
        OverHeads(ctx.core->GetMemoryManager()->GetEntity());
        gamenames::Hide(false);
        SyncGameNames(ctx);
    }

    // The client write is in only while the plates are on and the player wants the game's names hidden.
    void NameplateModule::SyncGameNames(Context& ctx)
    {
        if (!show_ || !hideGame_)
        {
            if (gamenames::Installed())
                gamenames::Remove();
            return;
        }
        if (gamenames::Installed() || hideFailed_)
            return;
        std::string why;
        if (!gamenames::Install(ctx.core->GetMemoryManager()->GetEntity(), why))
        {
            hideFailed_ = true;
            ctx.Print("Nameplates: the game's own names stay on: " + why + ".");
        }
    }

    // This frame's plates, drawn farthest first: the nearest kMaxPlates monsters in range, rendered and alive, and everyone
    // else the game asked for a name for (yourself, players, NPCs, pets, monsters farther away), as far as it names them.
    void NameplateModule::Collect(Context& ctx)
    {
        plates_.clear();
        auto* mm  = ctx.core->GetMemoryManager();
        auto* ent = mm->GetEntity();
        for (const uint16_t i : mod::NearbyMobs(ctx))
        {
            if (ent->GetRawEntity(i) == nullptr || !rendered::IsRendered(ent->GetRenderFlags0(i)))
                continue;
            if (rendered::IsMonster(ent->GetSpawnFlags(i)) && ent->GetHPPercent(i) == 0)
                continue;
            const float dist = std::sqrt(std::max(0.0f, ent->GetDistance(i)));
            if (dist <= range_)
                plates_.push_back(Plate{i, dist, nullptr, {}, PlateText::Face::Name});
        }
        const auto nearer = [](const Plate& a, const Plate& b) { return a.dist < b.dist; };
        if (plates_.size() > kMaxPlates)
        {
            std::nth_element(plates_.begin(), plates_.begin() + kMaxPlates, plates_.end(), nearer);
            plates_.resize(kMaxPlates);
        }
        const size_t monsters = plates_.size();
        const auto faceOf     = [&](uint16_t index) {
            return lettering::For(letters_, rendered::IsMonster(ent->GetSpawnFlags(index))) == lettering::Style::Classic ? PlateText::Face::Classic : PlateText::Face::Name;
        };
        for (const gamenames::Asked& a : asked_)
        {
            if (ent->GetRawEntity(a.index) == nullptr)
                continue;
            const auto end = plates_.begin() + static_cast<std::ptrdiff_t>(monsters);
            if (std::find_if(plates_.begin(), end, [&](const Plate& p) { return p.index == a.index; }) == end)
                plates_.push_back(Plate{a.index, std::sqrt(std::max(0.0f, ent->GetDistance(a.index))), &a, nameicons::Split(a.text), faceOf(a.index)});
        }
        for (const gamenames::Asked& a : crowd_.names)
            plates_.push_back(Plate{a.index, 10.0f, &a, nameicons::Split(a.text), faceOf(a.index)});
        std::sort(plates_.begin(), plates_.end(), [](const Plate& a, const Plate& b) { return a.dist > b.dist; });
    }

    // /fpui np crowd: that many made-up names around you for kCrowdFrames, to see what a busy town costs.
    void NameplateModule::StepCrowd(Context& ctx)
    {
        constexpr int kCrowdFrames = 90;
        if (crowd_.want > 0 && crowd_.names.empty())
        {
            auto* mm          = ctx.core->GetMemoryManager();
            auto* ent         = mm->GetEntity();
            const uint32_t me = mm->GetParty()->GetMemberTargetIndex(0);
            ++crowd_.runs; // other names each time: none has its picture yet
            for (int i = 0; i < crowd_.want; ++i)
            {
                gamenames::Asked a;
                a.index = static_cast<uint16_t>(me);
                // Rings of 16 around you, 2 yalms apart.
                const float turn = static_cast<float>(i) * 6.2832f / 16.0f, away = 3.0f + 2.0f * static_cast<float>(i / 16);
                a.x = ent->GetLocalPositionX(me) + away * std::cos(turn);
                a.y = ent->GetLocalPositionZ(me) - 2.0f;
                a.z = ent->GetLocalPositionY(me) + away * std::sin(turn);
                a.color     = 0x80808080u;
                a.iconColor = 0x101010u + static_cast<uint32_t>(crowd_.runs * 7 + i) * 0x0B1D35u % 0xE0E0E0u; // a linkshell each: every pearl is its own picture
                ::sprintf_s(a.text, "\x92 Crowd%c%c%c", 'a' + crowd_.runs % 26, 'a' + i / 26, 'a' + i % 26);
                crowd_.names.push_back(a);
            }
            crowd_.frames = 0, crowd_.slowest = crowd_.total = 0;
        }
        else if (!crowd_.names.empty() && ++crowd_.frames >= kCrowdFrames)
        {
            char b[160]{};
            ::sprintf_s(b, "Nameplates: a crowd of %d took %.2f ms a frame on average, %.2f ms in the slowest.", crowd_.want,
                crowd_.total * 1000.0 / kCrowdFrames, crowd_.slowest * 1000.0);
            ctx.Print(b);
            crowd_.names.clear();
            crowd_.want = 0;
        }
    }

    // Moves players' and NPCs' names from the spot they stand on to over their heads. Monsters' plates keep their height.
    void NameplateModule::OverHeads(host::Entity* ent)
    {
        constexpr uint32_t kEngaged = 1; // an entity's status in a fight
        constexpr double kForget = 1.0; // seconds unseen: the name starts over the head, not where it last was
        const double now = NowS();
        for (gamenames::Asked& a : asked_)
        {
            if (rendered::IsMonster(ent->GetSpawnFlags(a.index)))
                continue;
            const headanchor::Vec3 game{a.x, a.y, a.z};
            const headanchor::Vec3 to = a.hasHead ? headanchor::Shift(game, ent->GetLocalPositionZ(a.index), a.head) : headanchor::Vec3{};
            Moved& m = moved_[a.index];
            const bool seen = now - m.at <= kForget;
            if (!seen)
                m = Moved{};
            constexpr float kStep = 0.005f; // yalms
            const bool moves = std::fabs(a.x - m.stood.x) + std::fabs(a.y - m.stood.y) + std::fabs(a.z - m.stood.z) > kStep;
            const auto by    = m.rest.Next(to, ent->GetLocalPositionYaw(a.index), seen && (moves || ent->GetStatus(a.index) == kEngaged),
                   seen ? static_cast<float>(now - m.at) : 0.0f);
            m.stood = game;
            m.at    = now;
            a.x += by.x, a.y += by.y, a.z += by.z;
        }
        if (moved_.size() > 2 * gamenames::kMaxNames)
            for (auto it = moved_.begin(); it != moved_.end();)
                it = now - it->second.at > kForget ? moved_.erase(it) : std::next(it);
    }

    void NameplateModule::Render(Context& ctx, host::Gui* gui)
    {
        (void)gui;
        if (!show_ || ctx.underUi == nullptr || !ctx.camera.Fresh() || mod::Zoning(ctx) || mod::GameInterfaceHidden() == 1)
            return;
        StepCrowd(ctx);
        const double start = NowS();
        Collect(ctx);
        Draw(ctx);
        crowd_.slowest = std::max(crowd_.slowest, NowS() - start);
        crowd_.total += NowS() - start;
    }

    namespace
    {
        // Ember Glow plate (glow pack section 3), 1080p logical sizes at a scale of 1.
        constexpr float kGlyphPx = 12.0f, kGlyphGap = 3.0f, kHpH = 2.0f, kHpMinW = 64.0f, kInfoPx = 10.0f, kRowGap = 2.0f;
        constexpr float kIconSize = 17.0f, kIconGap = 2.0f; // the game's icons beside a name
        constexpr float kTargetNamePx = 17.0f, kWalkNamePx = 15.0f, kLevelLinePx = 10.0f;
        constexpr uint32_t kBrass = 0xe8c27a, kEmber = 0xf08a3c, kPartyClaim = 0xf26b5c, kOtherClaim = 0xc78cf2, kMuted = 0xb5a994;
        constexpr const char* kIconFiles[8] = {"Sight", "Sound", "Scent", "Blood", "Magic", "JA", "TrueSight", "Link"};
        // Glyph order on the plate: true sight first (it is the one that matters with invisible), links last.
        constexpr int kGlyphOrder[8] = {6, 0, 1, 2, 3, 4, 5, 7};
        constexpr uint32_t kColorDefaults[6] = {0xe5604a, 0xf08a3c, kPartyClaim, kOtherClaim, kBrass, 0xb48ae6};

        auto RgbOf(uint32_t rrggbbaa) -> uint32_t { return rrggbbaa >> 8; }
        auto ToRgba(uint32_t rgb, float a) -> Rgba
        {
            return Rgba{static_cast<float>((rgb >> 16) & 0xFF) / 255.0f, static_cast<float>((rgb >> 8) & 0xFF) / 255.0f,
                static_cast<float>(rgb & 0xFF) / 255.0f, a};
        }
        auto FormatName(uint32_t f) -> const char*
        {
            switch (f)
            {
            case 0: return "none seen yet";
            case 73: return "D15S1 (stencil)";
            case 75: return "D24S8 (stencil)";
            case 79: return "D24X4S4 (stencil)";
            case 77: return "D24X8 (no stencil)";
            case 80: return "D16 (no stencil)";
            case 71: return "D32 (no stencil)";
            default: return "other (no stencil)";
            }
        }
    } // namespace

    auto NameplateModule::GlowColor(int which) const -> uint32_t
    {
        return glowColor_[which] >= 0 ? static_cast<uint32_t>(glowColor_[which]) : kColorDefaults[which];
    }

    void NameplateModule::Draw(Context& ctx)
    {
        auto& out = static_cast<Mask*>(ctx.underUi)->overlay_;
        auto* mm  = ctx.core->GetMemoryManager();
        auto* ent = mm->GetEntity();
        if (whitePath_.empty())
        {
            whitePath_ = ctx.resourceDir + "white.png";
            for (int b = 0; b < 8; ++b)
                iconPath_[b] = ctx.resourceDir + "mobdb\\icons\\" + kIconFiles[b] + ".png";
        }
        IDirect3DTexture8* white = ctx.textures != nullptr ? ctx.textures->File(whitePath_) : nullptr;
        const float W = ctx.layout.screenW, H = ctx.layout.screenH;
        const float res  = H / 1080.0f * scale_;
        const float lift = (gamenames::Installed() ? kLiftAlone : kLiftOverGameName) * res;
        auto* tgt        = mm->GetTarget();
        const bool subOn = tgt != nullptr && tgt->GetIsSubTargetActive() != 0;
        const uint32_t target = tgt != nullptr ? tgt->GetTargetIndex(0) : 0u;
        const uint32_t sub    = subOn ? tgt->GetTargetIndex(1) : 0u;
        const uint32_t frame  = ctx.camera.frame;
        const int myLevel     = static_cast<int>(mm->GetPlayer()->GetMainJobLevel());
        auto* party           = mm->GetParty();
        const uint32_t me     = party->GetMemberTargetIndex(0);
        const bool engaged    = me != 0 && ent->GetRawEntity(me) != nullptr && ent->GetStatus(me) == 1;
        auto partyClaim = [&](uint32_t claim) {
            claim &= 0x00FFFFFFu;
            for (uint32_t m = 0; claim != 0 && m < 18; ++m)
                if (party->GetMemberIsActive(m) != 0 && (party->GetMemberServerId(m) & 0x00FFFFFFu) == claim)
                    return true;
            return false;
        };
        const double now = NowS();

        // This frame's outline candidates; the set itself is chosen after the loop.
        struct Cand
        {
            uintptr_t actor;
            float dist;
            uint8_t state;
            uint32_t rgb;
            float alpha;
            bool attacker;
        };
        std::vector<Cand> cands;
        const float userAlpha = std::clamp(glowAlpha_, 20.0f, 100.0f) / 100.0f;

        // New names' pictures nearest first: PlateText makes only so many a frame, the rest come in the next ones.
        for (auto p = plates_.rbegin(); p != plates_.rend(); ++p)
            if (const char* name = p->asked != nullptr ? p->name.text : ent->GetName(p->index); name != nullptr)
                (void)text_.Get(p->face, name, frame);

        char line[96]{};
        for (const Plate& p : plates_)
        {
            const uint16_t i   = p.index;
            const nameicons::Name& asked = p.name;
            const char* name             = p.asked != nullptr ? asked.text : ent->GetName(i);
            // A monster past the range, or dead, has only its name, unless it's the target.
            const bool monster = rendered::IsMonster(ent->GetSpawnFlags(i)) &&
                                 (p.asked == nullptr || i == target || (subOn && i == sub) || (range_ >= kMaxRange && ent->GetHPPercent(i) != 0));
            ImVec2 at;
            const platebb::Vec3 head = p.asked != nullptr && !monster ? platebb::Vec3{p.asked->x, p.asked->y, p.asked->z}
                                                          : platebb::Vec3{ent->GetLocalPositionX(i), ent->GetLocalPositionZ(i) - HeadHeight(ent, i), ent->GetLocalPositionY(i)};
            if (name == nullptr || name[0] == '\0' || !mod::ProjectToScreen(ctx.camera, W, H, head.x, head.y, head.z, at))
                continue;
            // In the world (depth-tested) when the scene hook is up or a scene copier has them drawn over the scene
            // (worldring DrawFront), else flat on the under-UI pass.
            const platebb::Frame world = ctx.ring.hooked || ctx.ring.front ? platebb::MakeFrame(ctx.camera.view, ctx.camera.proj, W, H, head, kPlatePull) : platebb::Frame{};
            auto emit = [&](const SpriteQuad& q) {
                if (!world.ok)
                {
                    out.push_back(q);
                    return;
                }
                WorldSprite s;
                const float px[4] = {q.x - at.x, q.x + q.w - at.x, q.x + q.w - at.x, q.x - at.x};
                const float py[4] = {q.y - at.y, q.y - at.y, q.y + q.h - at.y, q.y + q.h - at.y};
                for (int c = 0; c < 4; ++c)
                {
                    const platebb::Vec3 v = platebb::At(world, px[c], py[c]);
                    s.corner[c][0] = v.x, s.corner[c][1] = v.y, s.corner[c][2] = v.z;
                }
                s.tex   = q.tex;
                s.u1    = q.u1;
                s.v1    = q.v1;
                s.color = Argb(q.color);
                ctx.worldSprites.sprites.push_back(s);
                ctx.worldSprites.want = true;
            };
            const bool isTarget = i == target;
            if (isTarget)
                ctx.plateTarget = i, ctx.plateTargetFrame = frame;
            const bool isSub    = subOn && i == sub && i != target;
            const float reach   = std::clamp(p.dist / (p.asked != nullptr ? kMaxRange : range_), 0.0f, 1.0f);
            const float size    = res * (fade_ && !isTarget ? 1.0f - (1.0f - kFarScale) * reach : 1.0f);
            const float alpha   = isTarget || isSub || !fade_ || reach <= kFadeFrom ? 1.0f : 1.0f - (1.0f - kFarAlpha) * (reach - kFadeFrom) / (1.0f - kFadeFrom);

            // Colours: name by con, outline / glow by stance (claim on the target, brass on the sub-target).
            Rgba nameColor  = p.asked != nullptr ? GameColor(p.asked->color) : ember::Hex(kLevelColor);
            Rgba levelColor = ember::Hex(kLevelColor);
            uint32_t glowRgb = 0;
            float textGlow   = 0.0f;
            aggro::MobFacts facts{};
            aggro::Con con = aggro::Con::Unknown;
            if (monster)
            {
                facts                  = mod::MobFactsOf(ctx, i);
                const aggro::Stance st = mod::MobStance(ctx, i);
                con                    = aggro::ConOf(facts, myLevel);
                nameColor              = ember::Hex(con != aggro::Con::Unknown ? aggro::ConColor(con) : aggro::ColorOf(st));
                levelColor             = Rgba{nameColor.r * 0.88f, nameColor.g * 0.88f, nameColor.b * 0.88f, 1.0f};
                uint32_t stanceRgb     = RgbOf(aggro::ColorOf(st));
                if (st == aggro::Stance::Attacks)
                    stanceRgb = GlowColor(0);
                else if (st == aggro::Stance::NmAttacks)
                    stanceRgb = GlowColor(1);
                else if (st == aggro::Stance::Placeholder)
                    stanceRgb = GlowColor(5);
                glowRgb = stanceRgb;
                if (isTarget)
                {
                    const uint32_t claim = ent->GetClaimStatus(i) & 0x00FFFFFFu;
                    if (claim != 0)
                        glowRgb = partyClaim(claim) ? GlowColor(2) : GlowColor(3);
                }
                else if (isSub)
                    glowRgb = GlowColor(4);
                const glow::State gstate = isTarget ? glow::State::Target : isSub ? glow::State::SubTarget : glow::State::Ambient;
                const glow::Tokens tk    = glow::TokensFor(gstate, glowQuality_, glowBloom_);
                textGlow = glow_ && !engaged ? tk.textGlow * std::clamp(glowText_, 0.0f, 100.0f) / 100.0f : 0.0f;
                const bool attacker = st == aggro::Stance::Attacks || st == aggro::Stance::NmAttacks ||
                                      (st == aggro::Stance::Placeholder && facts.aggressive && con != aggro::Con::TooWeak);
                if (const uintptr_t actor = ent->GetActorPointer(i); actor != 0)
                    cands.push_back(Cand{actor, p.dist, static_cast<uint8_t>(gstate), glowRgb,
                        userAlpha * (gstate == glow::State::Ambient ? glow::Fade(p.dist, std::max(glowRange_, 10.5f)) : 1.0f), attacker});
                if (facts.notorious)
                    glowRgb = kEmber; // the text glow on NMs is ember whatever the outline
            }
            if (isTarget)
                nameColor = Brighten(nameColor, kTargetBrighten);

            // Laid out bottom-up from the head anchor: [distance or cast] [HP line] level line, name, glyphs.
            float bottom = std::floor(at.y - lift);
            auto quad = [&](IDirect3DTexture8* tex, float x, float y, float w, float h, float u1, float v1, Rgba c) {
                emit(SpriteQuad{tex, x, y, w, h, 0.0f, 0.0f, u1, v1, Rgba{c.r, c.g, c.b, c.a * alpha}});
            };
            const PlateText::Image* nameImg = text_.Get(p.face, name, frame);
            if (nameImg == nullptr)
                continue;
            const float namePx = isTarget ? kTargetNamePx : kWalkNamePx;
            const float nameK  = namePx * size / static_cast<float>(PlateText::kNamePx);
            const float nameW  = nameImg->w * nameK, nameH = nameImg->h * nameK;
            const float infoK  = kInfoPx * size / static_cast<float>(PlateText::kLevelPx);

            if (monster && isTarget)
            {
                // Distance, or the cast and the distance, with a 1 px progress line under the spell.
                char dist[16];
                ::sprintf_s(dist, "%.1fy", static_cast<double>(p.dist));
                const ActorCast* cast = nullptr;
                if (const auto it = ctx.actorCasts.find(ent->GetServerId(i));
                    it != ctx.actorCasts.end() && it->second.state == ActorCast::State::Casting && now - it->second.start < std::max(1.0, it->second.length) + 1.0)
                    cast = &it->second;
                const PlateText::Image* di = text_.Get(PlateText::Face::Level, dist, frame);
                const PlateText::Image* ci = cast != nullptr ? text_.Get(PlateText::Face::Level, cast->name.c_str(), frame) : nullptr;
                if (di != nullptr)
                {
                    const float gap = ci != nullptr ? std::floor(6.0f * size) : 0.0f;
                    const float cw = ci != nullptr ? ci->w * infoK : 0.0f, dw = di->w * infoK;
                    const float th = std::max(ci != nullptr ? ci->h : 0.0f, di->h) * infoK;
                    const float lineH = ci != nullptr ? std::max(1.0f, std::floor(size)) + std::floor(2.0f * size) : 0.0f;
                    float x = std::floor(at.x - (cw + gap + dw) * 0.5f);
                    const float ty = std::floor(bottom - lineH - th);
                    if (ci != nullptr)
                    {
                        const float frac = cast->length > 0.0 ? static_cast<float>(std::clamp((now - cast->start) / cast->length, 0.0, 1.0)) : 1.0f;
                        const float lh   = std::max(1.0f, std::floor(size));
                        if (white != nullptr)
                        {
                            quad(white, x, bottom - lh, cw, lh, 1, 1, Rgba{0.035f, 0.043f, 0.086f, 0.86f});
                            quad(white, x, bottom - lh, std::floor(cw * frac), lh, 1, 1, ToRgba(kEmber, 1.0f));
                        }
                        quad(ci->tex, x, ty, cw, ci->h * infoK, ci->u1, ci->v1, ToRgba(kEmber, 1.0f));
                        x += cw + gap;
                    }
                    quad(di->tex, x, ty, dw, di->h * infoK, di->u1, di->v1, ToRgba(kMuted, 1.0f));
                    bottom = ty + std::floor(th * (1.0f - kLineStep));
                }
                // HP line: max(name width, 64) wide, 2 px, green / brass / red by HP.
                if (white != nullptr)
                {
                    const float hp = static_cast<float>(ent->GetHPPercent(i)) / 100.0f;
                    const float lw = std::floor(std::max(nameW, kHpMinW * size)), lh = std::max(1.0f, std::floor(kHpH * size));
                    const float lx = std::floor(at.x - lw * 0.5f), ly = std::floor(bottom - lh - kRowGap * size);
                    const uint32_t hc = hp > 0.5f ? 0x8cd19e : hp > 0.25f ? kBrass : 0xe6806f;
                    quad(white, lx, ly, lw, lh, 1, 1, Rgba{0.035f, 0.043f, 0.086f, 0.86f});
                    quad(white, lx, ly, std::floor(lw * std::clamp(hp, 0.0f, 1.0f)), lh, 1, 1, ToRgba(hc, 1.0f));
                    bottom = ly - std::floor(kRowGap * size);
                }
            }

            // Level line: "LV 60-63 . TOUGH", then " . NM" in ember (the dot is a middle dot).
            if (monster && facts.maxLevel > 0)
            {
                const char* cn = aggro::ConName(con);
                if (facts.minLevel > 0 && facts.minLevel != facts.maxLevel)
                    ::sprintf_s(line, "LV %d-%d%s%s", facts.minLevel, facts.maxLevel, cn[0] != '\0' ? "  \xB7  " : "", cn);
                else
                    ::sprintf_s(line, "LV %d%s%s", facts.maxLevel, cn[0] != '\0' ? "  \xB7  " : "", cn);
                const PlateText::Image* lv = text_.Get(PlateText::Face::Level, line, frame);
                const PlateText::Image* nm = facts.notorious ? text_.Get(PlateText::Face::Level, "  \xB7  NM", frame) : nullptr;
                if (lv != nullptr)
                {
                    const float k  = kLevelLinePx * size / static_cast<float>(PlateText::kLevelPx);
                    const float lw = lv->w * k, nw = nm != nullptr ? nm->w * k : 0.0f, th = lv->h * k;
                    const float x  = std::floor(at.x - (lw + nw) * 0.5f);
                    quad(lv->tex, x, bottom - th, lw, th, lv->u1, lv->v1, levelColor);
                    if (nm != nullptr)
                        quad(nm->tex, x + lw, bottom - th, nw, nm->h * k, nm->u1, nm->v1, ToRgba(kEmber, 1.0f));
                    bottom -= std::floor(th * kLineStep);
                }
            }

            // Name, with its glow under it.
            const float nx = std::floor(at.x - nameW * 0.5f), ny = bottom - nameH;
            if (textGlow > 0.01f && glowRgb != 0)
                if (const PlateText::Image* g = text_.GetGlow(name, frame); g != nullptr)
                    quad(g->tex, std::floor(nx + g->ox * nameK), std::floor(ny + g->oy * nameK), g->w * nameK, g->h * nameK, g->u1, g->v1,
                        ToRgba(glowRgb, textGlow));
            quad(nameImg->tex, nx, ny, nameW, nameH, nameImg->u1, nameImg->v1, nameColor);

            // The game's icons, in front of the name, which stays centred.
            const float iconH = std::floor(kIconSize * size), iconGap = std::floor(kIconGap * size);
            float ix          = nx - iconGap - static_cast<float>(asked.count) * (iconH + iconGap);
            for (size_t k = 0; k < asked.count; ++k, ix += iconH + iconGap)
            {
                const nameicons::Icon& icon = *asked.icons[k];
                const bool pearl            = icon.shape == nameicons::Shape::Pearl;
                const PlateText::Image* s   = pearl ? text_.GetPearl(nameicons::ShellRgb(p.asked->iconColor), frame) : text_.GetGameIcon(icon.sheet);
                const bool whole            = pearl || s != nullptr; // in its own colours, with nothing to write on it
                if (!whole)
                    s = text_.GetShape(icon.shape);
                if (s == nullptr)
                    continue;
                const float iy  = std::floor(ny + (nameH - iconH) * 0.5f);
                const Rgba tint = whole ? Rgba{1, 1, 1, nameColor.a} : ToRgba(icon.rgb, nameColor.a);
                quad(s->tex, ix, iy, iconH, iconH, s->u1, s->v1, tint);
                if (const PlateText::Image* g = whole ? nullptr : text_.Get(PlateText::Face::Name, icon.glyph, frame); g != nullptr)
                {
                    const float fit = std::min(iconH * 0.95f / g->h, iconH * 0.95f / g->w);
                    const float gw = g->w * fit, gh = g->h * fit;
                    quad(g->tex, ix + (iconH - gw) * 0.5f, iy + (iconH - gh) * 0.5f, gw, gh, g->u1, g->v1, Rgba{1, 1, 1, nameColor.a});
                }
            }
            bottom -= std::floor(nameH * kLineStep);

            // Glyph row: how it notices you (aggressive monsters), and links.
            if (monster && ctx.textures != nullptr)
            {
                IDirect3DTexture8* icons[8]{};
                int n = 0;
                for (const int b : kGlyphOrder)
                    if ((facts.detect & (1u << b)) != 0 && (facts.aggressive || b == 7))
                        if (IDirect3DTexture8* t = ctx.textures->File(iconPath_[b]); t != nullptr)
                            icons[n++] = t;
                if (n > 0)
                {
                    const float gp = std::max(8.0f, std::floor(kGlyphPx * size * 0.5f) * 2.0f), gap = std::floor(kGlyphGap * size);
                    float x        = std::floor(at.x - (static_cast<float>(n) * gp + static_cast<float>(n - 1) * gap) * 0.5f);
                    const float y  = std::floor(bottom - gp - kRowGap * size);
                    for (int k = 0; k < n; ++k, x += gp + gap)
                        quad(icons[k], x, y, gp, gp, 1, 1, Rgba{1, 1, 1, 1});
                }
            }
        }
        gamenames::Hide(true); // every name the game asked for has its plate
        text_.Trim(frame);

        // The outline set: target and sub-target, then (by "who") the nearest others in the glow range, 8 at most.
        GlowSet& gs = ctx.glow;
        gs.on       = glow_;
        gs.count    = 0;
        gs.quality  = glowQuality_;
        gs.bloom    = glowBloom_;
        gs.width    = glowWidth_;
        if (!glow_)
            return;
        std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) {
            if ((a.state != 0) != (b.state != 0))
                return a.state != 0; // target and sub-target first
            return a.dist < b.dist;
        });
        int ambient = 0;
        for (const Cand& c : cands)
        {
            if (gs.count >= GlowSet::kMax)
                break;
            if (c.state == 0)
            {
                if (glowWho_ == 0 || (glowWho_ == 1 && !c.attacker) || c.dist > glowRange_ || ambient >= 8)
                    continue;
                ++ambient;
            }
            GlowEntry& e = gs.e[gs.count];
            e.actor      = c.actor;
            e.ref        = static_cast<uint8_t>(gs.count + 1);
            e.state      = c.state;
            e.rgb        = c.rgb;
            e.alpha      = c.alpha;
            gs.minActor  = gs.count == 0 ? c.actor : std::min(gs.minActor, c.actor);
            gs.maxActor  = gs.count == 0 ? c.actor : std::max(gs.maxActor, c.actor);
            ++gs.count;
        }
    }

    void NameplateModule::RenderSettings(Context& ctx, host::Gui* gui)
    {
        cfg::Grid g(gui, ctx);
        bool ch = g.Toggle("Enabled", "Everyone's name, in FarplaneUI's letters. Over each monster in range also its /check rating, by colour, its level, "
                                      "how it notices you (from the built-in monster data), and for your target its HP, distance and any cast.", show_);
        showChosen_ |= ch;
        if (g.Slider("Range", "Yalms. Monsters farther away have only their name. At 50, every monster you can see a name for has its full plate.", range_, kMinRange, kMaxRange, "%.0f"))
            ch = rangeChosen_ = true;
        ch |= g.Slider("Scale", "Size of the plates.", scale_, kMinScale, kMaxScale, "%.2f");
        ch |= g.Toggle("Fade with distance", "Far plates shrink and fade. Off: every plate the same size.", fade_);
        static const char* const kLetters[lettering::kStyles] = {"Farplane", "Classic"};
        int letters = static_cast<int>(letters_);
        if (g.Choice("Player and NPC names", "Farplane: the monster plates' letters. Classic: slanted and widely spaced, like the game's own names.", letters,
                kLetters, lettering::kStyles))
            letters_ = lettering::FromInt(letters), ch = true;
        const bool hideWas = hideGame_;
        ch |= g.Toggle("Hide the game's nameplates", "While plates are on they stand in for the game's own names, which it then doesn't draw. "
                                                     "This changes one call in the game's code, and puts it back when turned off or unloaded.", hideGame_);
        if (hideGame_ && !hideWas)
            hideFailed_ = false; // look for the client's code again
        g.Info("Game names", !show_ || !hideGame_ ? "Shown." : gamenames::Installed() ? "Hidden." : "Shown (the client's code was not found).");
        g.Info("Colours", "Name and level by /check: grey too weak, blues easy prey, green decent challenge, white even match, yellow tough, "
                          "orange very tough, red incredibly tough.");

        g.Section("Ember Glow");
        ch |= g.Toggle("Outline and glow", "An outline around the monster's own model in its plate colour (red will attack you, orange an NM, "
                                           "purple a placeholder; brass on the sub-target; your target red when your party has claimed it, purple "
                                           "for someone else's), and a soft glow under its name. Walls still hide the outline. /fpui np glow.", glow_);
        static const char* const kWho[] = {"Target", "Attackers", "All"};
        ch |= g.Choice("Who", "Target: only your target and sub-target. Attackers: also monsters that will attack you, within the glow range. "
                              "All: every plated monster in the glow range. 8 at most besides the target.", glowWho_, kWho, 3);
        ch |= g.Slider("Width", "Outline width in pixels at 1080p.", glowWidth_, 1.0f, 4.0f, "%.1f");
        ch |= g.Toggle("Bloom", "A soft second and third ring around the target and sub-target.", glowBloom_);
        static const char* const kQuality[] = {"Low", "Medium", "High"};
        ch |= g.Choice("Quality", "Copies per ring: 8, 12 or 16 (walk-by outlines one step lower). Higher is smoother and costs more.", glowQuality_, kQuality, 3);
        ch |= g.Slider("Opacity", "Outline opacity, percent.", glowAlpha_, 20.0f, 100.0f, "%.0f");
        ch |= g.Slider("Glow range", "Yalms: walk-by outlines stop here and fade from 10 yalms.", glowRange_, 5.0f, 50.0f, "%.0f");
        ch |= g.Slider("Text glow", "Strength of the glow under names, percent. Off on monsters while you are engaged.", glowText_, 0.0f, 100.0f, "%.0f");
        const auto& st = ctx.glow.stats;
        char b[200];
        ::sprintf_s(b, "Depth buffer %s. Last frame: %u model draws, %u outlined, %u draws added.%s", FormatName(st.depthFormat), st.candidates,
            st.owned, st.extraDraws, st.faults != 0 ? " Stopped after an error." : "");
        g.Info("Status", b);
        g.Info("Credits", "Outline technique inspired by HeadsUp (github.com/Subligar/headsup); no code used.");
        if (ch)
            ctx.MarkDirty();
    }

    auto NameplateModule::GlowCommand(Context& ctx, const std::vector<std::string>& args) -> bool
    {
        const std::string a = args.size() > 1 ? ui::Lower(args[1]) : std::string("toggle");
        const std::string v = args.size() > 2 ? ui::Lower(args[2]) : std::string();
        char b[400]{};
        auto number = [&](float lo, float hi, float& out, const char* what) {
            float f = 0.0f;
            if (!ui::ParseFloat(v, f) || f < lo || f > hi)
            {
                ::sprintf_s(b, "Ember Glow: %s takes %.0f to %.0f.", what, static_cast<double>(lo), static_cast<double>(hi));
                ctx.Print(b);
                return false;
            }
            out = f;
            return true;
        };
        if (a == "on" || a == "off" || a == "toggle")
            glow_ = a == "toggle" ? !glow_ : a == "on";
        else if (a == "who" && (v == "target" || v == "attackers" || v == "all"))
            glowWho_ = v == "target" ? 0 : v == "attackers" ? 1 : 2;
        else if (a == "width")
        {
            if (!number(1.0f, 4.0f, glowWidth_, "width"))
                return true;
        }
        else if (a == "bloom" && (v == "on" || v == "off"))
            glowBloom_ = v == "on";
        else if (a == "quality" && (v == "low" || v == "med" || v == "medium" || v == "high"))
            glowQuality_ = v == "low" ? 0 : v == "high" ? 2 : 1;
        else if (a == "alpha")
        {
            if (!number(20.0f, 100.0f, glowAlpha_, "alpha"))
                return true;
        }
        else if (a == "range")
        {
            if (!number(5.0f, 50.0f, glowRange_, "range"))
                return true;
        }
        else if (a == "text")
        {
            if (!number(0.0f, 100.0f, glowText_, "text"))
                return true;
        }
        else if (a == "color" || a == "colour")
        {
            int which = -1;
            for (int k = 0; k < 6; ++k)
                if (v == kGlowColorKeys[k])
                    which = k;
            const std::string hex = args.size() > 3 ? ui::Lower(args[3]) : std::string();
            uint32_t rgb          = 0;
            if (which < 0 || (hex != "default" && !ParseHex(hex, rgb)))
            {
                ctx.Print("Ember Glow: /fpui np glow color <attacks|nm|party|other|sub|ph> <rrggbb|default>");
                return true;
            }
            glowColor_[which] = hex == "default" ? -1 : static_cast<int32_t>(rgb);
        }
        else if (a == "status")
        {
            const auto& st = ctx.glow.stats;
            ::sprintf_s(b, "Ember Glow is %s. Depth buffer: %s. Last frame: %u draws, %u with a model shader, %u skipped for a non-identity "
                           "world, %u passed the mesh test, %u outlined (%u draws added), %u belonged to someone not outlined.%s",
                glow_ ? "on" : "off", FormatName(st.depthFormat), st.draws, st.shaderDraws, st.worldNotIdentity, st.candidates, st.owned,
                st.extraDraws, st.otherOwner,
                st.faults != 0 ? " The outline stopped after an error (reload to try again); the text glow still works." : "");
            ctx.Print(b);
            if (ctx.glow.hook == 1)
                ::sprintf_s(b, "Owner: the game's model draw (exact), %u draws. Glow set this frame: %d monsters.", st.exact, ctx.glow.count);
            else
                ::sprintf_s(b, "Owner: model-draw hook not in (%s). %u draws by vertex position, the rest by the stack scan (vertex buffer "
                               "pool %u, usage 0x%x). Glow set this frame: %d monsters, %d actors nearby.",
                    ctx.glow.hook == 0 ? "not tried yet" : ctx.glow.hookWhy, st.spatial, st.vbPool, st.vbUsage, ctx.glow.count,
                    ctx.glow.knownCount);
            ctx.Print(b);
            return true;
        }
        else
        {
            ctx.Print("/fpui np glow [on|off|toggle] | who target|attackers|all | width <1-4> | bloom on|off | quality low|med|high | "
                      "alpha <20-100> | range <5-50> | color <attacks|nm|party|other|sub|ph> <rrggbb|default> | text <0-100> | status");
            return true;
        }
        ctx.MarkDirty();
        ::sprintf_s(b, "Ember Glow: %s, who %s, width %.1f, bloom %s, quality %s, alpha %.0f, range %.0f, text %.0f.", glow_ ? "on" : "off",
            glowWho_ == 0 ? "target" : glowWho_ == 1 ? "attackers" : "all", static_cast<double>(glowWidth_), glowBloom_ ? "on" : "off",
            glowQuality_ == 0 ? "low" : glowQuality_ == 1 ? "medium" : "high", static_cast<double>(glowAlpha_), static_cast<double>(glowRange_),
            static_cast<double>(glowText_));
        ctx.Print(b);
        return true;
    }

    auto NameplateModule::Command(Context& ctx, const std::vector<std::string>& args) -> bool
    {
        const std::string sub = args.empty() ? std::string("toggle") : ui::Lower(args[0]);
        if (sub == "glow")
            return GlowCommand(ctx, args);
        if (sub == "on" || sub == "off" || sub == "toggle")
        {
            show_       = sub == "toggle" ? !show_ : sub == "on";
            showChosen_ = true;
            if (show_)
                hideFailed_ = false;
            ctx.MarkDirty();
            ctx.Print(std::string("Nameplates: ") + (show_ ? "on." : "off."));
            return true;
        }
        if (sub == "range")
        {
            float r = 0.0f;
            if (args.size() < 2 || !ui::ParseFloat(args[1], r) || !(r >= kMinRange && r <= kMaxRange))
            {
                char b[96]{};
                ::sprintf_s(b, "Nameplates: range takes yalms from %.0f to %.0f (now %.0f).", static_cast<double>(kMinRange),
                    static_cast<double>(kMaxRange), static_cast<double>(range_));
                ctx.Print(b);
                return true;
            }
            range_       = r;
            rangeChosen_ = true;
            ctx.MarkDirty();
            char b[64]{};
            ::sprintf_s(b, "Nameplates: range %.0f yalms.", static_cast<double>(range_));
            ctx.Print(b);
            return true;
        }
        if (sub == "lettering")
        {
            if (args.size() < 2 || !lettering::FromName(ui::Lower(args[1]), letters_))
                ctx.Print(std::string("Nameplates: lettering takes farplane or classic (now ") + lettering::kNames[static_cast<int>(letters_)] + ").");
            else
            {
                ctx.MarkDirty();
                ctx.Print(std::string("Nameplates: player and NPC names in ") + lettering::kNames[static_cast<int>(letters_)] + " letters.");
            }
            return true;
        }
        if (sub == "names")
        {
            for (const gamenames::Asked& a : asked_)
            {
                std::string hex;
                char b[200]{};
                for (const char* c = a.text; *c != '\0'; ++c)
                    if (static_cast<unsigned char>(*c) >= 0x80)
                        ::sprintf_s(b, "%02X ", static_cast<unsigned>(static_cast<unsigned char>(*c))), hex += b;
                auto* ent = ctx.core->GetMemoryManager()->GetEntity();
                ::sprintf_s(b, "Name %u: %s, icons %s, colour %08X, icon colour %08X, at %.2f %.2f %.2f, stands at %.2f %.2f %.2f", a.index, a.text, hex.c_str(), a.color,
                    a.iconColor, static_cast<double>(a.x), static_cast<double>(a.y), static_cast<double>(a.z), static_cast<double>(ent->GetLocalPositionX(a.index)),
                    static_cast<double>(ent->GetLocalPositionZ(a.index)), static_cast<double>(ent->GetLocalPositionY(a.index)));
                ctx.Print(b);
            }
            ctx.Print("Nameplates: the game asked for " + std::to_string(asked_.size()) + " names; " + std::to_string(gamenames::Refused()) + " left to it so far.");
            return true;
        }
        if (sub == "crowd")
        {
            float n = 0.0f;
            if (args.size() < 2 || !ui::ParseFloat(args[1], n) || !(n >= 1.0f && n <= static_cast<float>(gamenames::kMaxNames)))
                ctx.Print("Nameplates: crowd takes how many names, 1 to " + std::to_string(gamenames::kMaxNames) + ".");
            else if (crowd_.want == 0)
                crowd_.want = static_cast<int>(n);
            return true;
        }
        ctx.Print("/fpui nameplates (or np) [on | off | toggle | range <5-50> | lettering farplane|classic | glow ... | names | crowd <n>]");
        return true;
    }
} // namespace farplaneui
