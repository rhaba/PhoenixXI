/**
 * Farplane UI - Skill-up Finder (/fpui skillup, or Settings > Activities > Skill-up Finder).
 *
 * Pick one of your job's weapon or magic skills: it lists the zones and monsters that can still raise it, and shows where
 * the monsters are on the zone's map. It only shows things: it never targets, moves or sends anything.
 *
 * The rule and the monsters are src/skillup.hpp's. The skill level is the game's own (the Combat Skills and Magic Skills
 * pages), which counts skill from gear and merits: the server's rule doesn't, so the player can say how much that is.
 * Maps come from the minimap module (ctx.zoneMaps). The game can say which floor a place is on only for the zone you're in;
 * elsewhere a zone with several maps shows a place on every map it fits on, and says so.
 */
#include "common.hpp"
#include "../cfgui.hpp"
#include "../ember.hpp"
#include "../mapgrid.hpp"
#include "../skillup.hpp"
#include "../zonemap.hpp"
#include "invui.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace farplaneui
{
    namespace su = skillup;

    namespace
    {
        const ImVec4 kDim(0.66f, 0.65f, 0.66f, 1.0f), kIvory(0.93f, 0.91f, 0.86f, 1.0f), kAmber(0.95f, 0.75f, 0.40f, 1.0f),
            kCapped(0.55f, 0.72f, 0.95f, 1.0f), kError(0.95f, 0.45f, 0.40f, 1.0f);
        constexpr int kMostOver = 15, kMostGear = 60;

        auto ZoneName(Context& ctx, uint32_t zone) -> std::string
        {
            const char* n = ctx.core->GetResourceManager()->GetString("zones.names", zone);
            return n != nullptr && n[0] != '\0' ? std::string(n) : "Zone " + std::to_string(zone);
        }
        auto Levels(const su::Monster& m) -> std::string
        {
            return m.minLevel == m.maxLevel ? std::to_string(m.minLevel) : std::to_string(m.minLevel) + "-" + std::to_string(m.maxLevel);
        }
        auto Traits(const su::Monster& m) -> std::string
        {
            std::string s;
            const auto add = [&s](const char* what) { s += (s.empty() ? "" : ", ") + std::string(what); };
            if ((m.flags & su::Monster::Aggro) != 0)
                add("attacks on sight");
            if ((m.flags & su::Monster::Link) != 0)
                add("links");
            if ((m.flags & su::Monster::Night) != 0)
                add("night only");
            if ((m.flags & su::Monster::Weather) != 0)
                add("some weather only");
            return s;
        }
    } // namespace

    struct SkillupModule::Impl
    {
        bool open{false};
        Rect rect{160.0f, 110.0f, 980.0f, 600.0f};
        su::Db db;
        bool loaded{false};
        su::Filter filter;
        std::map<int, int> gear; // skill id -> levels of it that come from gear and merits
        int skill{0};

        // What the list was made for, and the list.
        struct Key
        {
            int skill{0}, job{0}, level{0}, own{0}, over{0};
            bool noAggro{false}, noLink{false}, always{false};
            auto operator==(const Key& o) const -> bool
            {
                return skill == o.skill && job == o.job && level == o.level && own == o.own && over == o.over && noAggro == o.noAggro &&
                       noLink == o.noLink && always == o.always;
            }
        } key;
        std::vector<su::ZoneMatch> found;
        uint32_t zone{0};
        const su::Monster* monster{nullptr}; // the one picked in that zone; null: all of them

        // The map shown.
        struct Dot
        {
            su::Point at;
            const su::Monster* monster{nullptr};
        };
        std::vector<zonemap::Page> pages;
        std::vector<Dot> dots;
        std::vector<int32_t> floors; // of each dot; empty when you aren't in the zone
        size_t page{0};
        uint32_t file{0};            // the page `map` is of
        ZoneMaps::Picture map;

        void FreeMap(void)
        {
            if (map.texture != nullptr)
                map.texture->Release();
            map  = {};
            file = 0;
        }
        auto Zone(void) const -> const su::ZoneMatch*
        {
            for (const auto& z : found)
                if (z.zone == zone)
                    return &z;
            return nullptr;
        }
        // The zone's or the picked monster's places, and the page that shows most of them.
        void Mark(Context& ctx, uint32_t here)
        {
            dots.clear();
            floors.clear();
            pages.clear();
            page = 0;
            const su::ZoneMatch* z = Zone();
            if (z == nullptr || ctx.zoneMaps == nullptr)
                return;
            for (const auto& m : z->monsters)
                if (monster == nullptr || monster == m.monster)
                    for (const auto& p : m.monster->places)
                        dots.push_back({p, m.monster});
            pages = ctx.zoneMaps->Pages(ctx, zone);
            std::vector<su::Point> places;
            for (const Dot& d : dots)
            {
                places.push_back(d.at);
                if (zone == here)
                    floors.push_back(ctx.zoneMaps->FloorAt(d.at.x, d.at.y, d.at.z));
            }
            page = zonemap::BestPage(pages, places, floors);
        }
    };

    SkillupModule::SkillupModule(void) : impl_(std::make_unique<Impl>()) {}
    SkillupModule::~SkillupModule(void) = default;

    void SkillupModule::Release(void) { impl_->FreeMap(); }

    void SkillupModule::Load(host::Config* cfg, const char* alias)
    {
        Impl& w = *impl_;
        ui::LoadRect(cfg, alias, "skillup", "win", w.rect);
        w.filter.over    = std::clamp(cfg->GetInt32(alias, "skillup", "over", w.filter.over), 0, kMostOver);
        w.filter.noAggro = cfg->GetBool(alias, "skillup", "noAggro", w.filter.noAggro);
        w.filter.noLink  = cfg->GetBool(alias, "skillup", "noLink", w.filter.noLink);
        w.filter.always  = cfg->GetBool(alias, "skillup", "always", w.filter.always);
        for (const su::Skill& s : su::Skills())
            w.gear[s.id] = std::clamp(cfg->GetInt32(alias, "skillup", ("gear" + std::to_string(s.id)).c_str(), 0), 0, kMostGear);
    }
    void SkillupModule::Save(host::Config* cfg, const char* alias) const
    {
        const Impl& w = *impl_;
        ui::SaveRect(cfg, alias, "skillup", "win", w.rect);
        ui::SetI(cfg, alias, "skillup", "over", w.filter.over);
        ui::SetB(cfg, alias, "skillup", "noAggro", w.filter.noAggro);
        ui::SetB(cfg, alias, "skillup", "noLink", w.filter.noLink);
        ui::SetB(cfg, alias, "skillup", "always", w.filter.always);
        for (const auto& [id, levels] : w.gear)
            ui::SetI(cfg, alias, "skillup", ("gear" + std::to_string(id)).c_str(), levels);
    }

    void SkillupModule::Open(Context& ctx)
    {
        Impl& w = *impl_;
        w.open  = true;
        if (!w.loaded)
        {
            w.loaded = w.db.Load(ctx.resourceDir + "skillup.dat");
            if (!w.loaded)
                ctx.Print("Skill-up Finder: " + w.db.Status() + ". Install FarplaneUI's resources folder again.");
        }
        // Start on the weapon in your hand.
        if (const uint16_t id = invui::Worn(ctx, 0); id != 0)
            if (const host::Item* item = ctx.core->GetResourceManager()->GetItemById(id); item != nullptr)
                for (const su::Skill& s : su::Skills())
                    if (s.id == item->Skill)
                        w.skill = s.id;
    }

    auto SkillupModule::Command(Context& ctx, const std::vector<std::string>& args) -> bool
    {
        const std::string sub = args.empty() ? std::string("toggle") : ui::Lower(args[0]);
        if (sub == "show" || (sub == "toggle" && !impl_->open))
            Open(ctx);
        else if (sub == "hide" || sub == "toggle")
            impl_->open = false;
        else
            ctx.Print("/fpui skillup [show|hide]: the Skill-up Finder, which lists the monsters that can still raise a skill");
        return true;
    }

    void SkillupModule::RenderSettings(Context& ctx, host::Gui* gui)
    {
        cfg::Grid g(gui, ctx);
        if (g.Button("Skill-up Finder", "Zones and monsters that can still raise one of your weapon or magic skills, with a map.", impl_->open ? "Close" : "Open"))
        {
            if (impl_->open)
                impl_->open = false;
            else
                Open(ctx);
        }
        g.Info("Data", impl_->loaded ? impl_->db.Status().c_str() : "Read when the window opens");
        g.Info("Source", "Skill caps, levels and spawn places from Phoenix's server data");
    }

    void SkillupModule::Render(Context& ctx, host::Gui* gui)
    {
        Impl& w = *impl_;
        if (!w.open)
        {
            w.FreeMap();
            return;
        }
        auto* mm     = ctx.core->GetMemoryManager();
        auto* player = mm != nullptr ? mm->GetPlayer() : nullptr;
        auto* party  = mm != nullptr ? mm->GetParty() : nullptr;
        if (player == nullptr || party == nullptr)
            return;
        mod::Panel p = mod::BeginPanel(ctx, gui, "##fpui_skillup_window", &w.open, false, Rect{}, w.rect, false, 0.97f, true);
        if (p.open)
        {
            const int job = player->GetMainJob(), level = player->GetMainJobLevel();
            const ImVec2 top = gui->GetCursorScreenPos();
            const float wide = gui->GetContentRegionAvail().x;
            cfg::PushFont(gui, cfg::Font::Medium, 15.0f);
            gui->SetCursorScreenPos(ImVec2(top.x, top.y + (cfg::kCloseSize - gui->GetTextLineHeight()) * 0.5f));
            gui->TextColored(ember::Ink(kAmber), "Skill-up Finder");
            cfg::PopFont(gui);
            cfg::CloseButton(gui, ctx, ImVec2(std::floor(top.x + wide - cfg::kCloseSize), std::floor(top.y)), w.open);
            gui->SetCursorScreenPos(ImVec2(top.x, top.y + cfg::kCloseSize + 6.0f));
            if (!w.loaded)
                gui->TextColored(ember::Ink(kError), "%s", w.db.Status().c_str());
            else if (job == 0 || level == 0)
                gui->TextColored(ember::Ink(kDim), "Log in to a character first.");
            else
            {
                const float h = std::max(260.0f, gui->GetContentRegionAvail().y), avail = gui->GetContentRegionAvail().x;
                const float skillW = 190.0f, mapW = std::clamp(avail * 0.42f, 260.0f, h);
                constexpr ImGuiChildFlags kPane = ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding;
                gui->PushStyleVar(ImGuiStyleVar_ChildRounding, ember::Corner(9.0f));
                gui->PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
                const Rgba fill = ember::Themed(0x1a1f38c8), edge = ember::Themed(0xe6b47946);
                gui->PushStyleColor(ImGuiCol_ChildBg, ImVec4(fill.r, fill.g, fill.b, fill.a));
                gui->PushStyleColor(ImGuiCol_Border, ImVec4(edge.r, edge.g, edge.b, edge.a));
                if (gui->BeginChild("##fpui_su_skills", ImVec2(skillW, h), kPane))
                    RenderSkills(gui, *player, job, level);
                gui->EndChild();
                gui->SameLine();
                if (gui->BeginChild("##fpui_su_list", ImVec2(std::max(260.0f, avail - skillW - mapW - 16.0f), h), kPane))
                    RenderList(ctx, gui, *player, job, level, party->GetMemberZone(0));
                gui->EndChild();
                gui->SameLine();
                if (gui->BeginChild("##fpui_su_map", ImVec2(0.0f, h), kPane))
                    RenderMap(ctx, gui, party->GetMemberZone(0));
                gui->EndChild();
                gui->PopStyleColor(2);
                gui->PopStyleVar(2);
            }
        }
        mod::EndPanel(p, &w.rect, false, ctx);
    }

    // Your job's skills, each with its level and cap.
    void SkillupModule::RenderSkills(host::Gui* gui, const IPlayer& player, int job, int level)
    {
        Impl& w = *impl_;
        if (w.db.Cap(w.skill, job, level) == 0)
            w.skill = 0; // the job doesn't have it
        for (const su::Skill& s : su::Skills())
        {
            const int cap = w.db.Cap(s.id, job, level);
            if (cap == 0)
                continue;
            if (w.skill == 0)
                w.skill = s.id;
            const auto have = player.GetCombatSkill(static_cast<uint32_t>(s.id));
            gui->PushID(s.id);
            const float right = gui->GetCursorPosX() + gui->GetContentRegionAvail().x;
            gui->PushStyleColor(ImGuiCol_Text, ember::Ink(have.IsCapped() ? kCapped : kIvory));
            if (gui->Selectable(s.name, w.skill == s.id))
                w.skill = s.id;
            if (have.IsCapped() && gui->IsItemHovered())
                gui->SetTooltip("%s is at its cap for level %d.", s.name, level);
            const std::string number = std::to_string(have.GetSkill()) + " / " + std::to_string(cap);
            gui->SameLine(right - gui->CalcTextSize(number.c_str()).x);
            gui->TextUnformatted(number.c_str());
            gui->PopStyleColor();
            gui->PopID();
        }
    }

    // What raises the picked skill: the advice, the filters, then the zones and their monsters.
    void SkillupModule::RenderList(Context& ctx, host::Gui* gui, const IPlayer& player, int job, int level, uint32_t here)
    {
        Impl& w = *impl_;
        const auto& skills = su::Skills();
        const auto skill   = std::find_if(skills.begin(), skills.end(), [&](const su::Skill& s) { return s.id == w.skill; });
        if (skill == skills.end())
        {
            w.found.clear();
            w.zone = 0, w.monster = nullptr;
            w.Mark(ctx, here);
            gui->TextWrapped("Your main job has no weapon or magic skill to raise.");
            return;
        }
        const auto have     = player.GetCombatSkill(static_cast<uint32_t>(skill->id));
        const int shown     = have.GetSkill(), own = std::max(0, shown - w.gear[skill->id]);
        const su::Need need = w.db.NeedFor(skill->id, job, level, own);
        const bool capped   = have.IsCapped() || need.minLevel == 0;
        const bool monsters = !capped && skill->way != su::Way::SelfCast;

        gui->TextColored(ember::Ink(kAmber), "%s %d of %d", skill->name, own, need.cap);
        if (capped)
            gui->TextWrapped("It's at its cap. It can go up again when you level.");
        else if (skill->way == su::Way::SelfCast)
            gui->TextWrapped("Your target's level is what counts, so cast on yourself: spells that take effect on you can raise it all the way to "
                             "your cap, anywhere.");
        else
            gui->TextWrapped("%s of level %d and up can raise it. Above your own level, they give no more skill.",
                skill->way == su::Way::Defend ? "Being attacked by monsters" : "Monsters", need.minLevel);

        bool changed = false;
        if (!have.IsCapped())
        {
            gui->SetNextItemWidth(130.0f);
            changed |= gui->SliderInt("from gear and merits", &w.gear[skill->id], 0, kMostGear);
            if (gui->IsItemHovered())
                gui->SetTooltip("The game's number counts skill from gear and merits, and that doesn't count for skill-ups.\nSet how much of your %s is from those.", skill->name);
        }
        if (monsters)
        {
            gui->SetNextItemWidth(130.0f);
            changed |= gui->SliderInt("levels above you", &w.filter.over, 0, kMostOver, "up to %d");
            changed |= gui->Checkbox("Leaves you alone", &w.filter.noAggro);
            if (gui->IsItemHovered())
                gui->SetTooltip("Leave out monsters that attack on sight.");
            gui->SameLine();
            changed |= gui->Checkbox("Doesn't link", &w.filter.noLink);
            gui->SameLine();
            changed |= gui->Checkbox("Every one works", &w.filter.always);
            if (gui->IsItemHovered())
                gui->SetTooltip("Leave out monsters whose lower levels don't raise the skill.");
        }
        if (changed)
            ctx.MarkDirty();
        gui->Separator();

        const Impl::Key key{monsters ? skill->id : 0, job, level, own, w.filter.over, w.filter.noAggro, w.filter.noLink, w.filter.always};
        if (!(key == w.key))
        {
            w.key     = key;
            w.found   = monsters ? w.db.Find(skill->id, job, level, own, w.filter) : std::vector<su::ZoneMatch>{};
            w.monster = nullptr;
            if (w.Zone() == nullptr)
                w.zone = w.found.empty() ? 0 : w.found.front().zone;
            w.Mark(ctx, here);
        }
        if (!monsters)
            return;
        if (w.found.empty())
        {
            gui->TextWrapped("No monster fits. Raise \"levels above you\" or clear a box.");
            return;
        }
        uint32_t zone              = w.zone;
        const su::Monster* monster = w.monster;
        if (gui->BeginChild("##fpui_su_zones", ImVec2(0.0f, 0.0f)))
            for (const auto& z : w.found)
            {
                const bool on = z.zone == w.zone;
                gui->PushID(static_cast<int>(z.zone));
                const std::string label = ZoneName(ctx, z.zone) + (z.zone == here ? "  (you're here)" : "");
                gui->PushStyleColor(ImGuiCol_Text, ember::Ink(on ? kAmber : kIvory));
                if (gui->Selectable(label.c_str(), on && w.monster == nullptr))
                    zone = z.zone, monster = nullptr;
                gui->PopStyleColor();
                if (on)
                    for (size_t i = 0; i < z.monsters.size(); ++i)
                    {
                        const su::Match& m = z.monsters[i];
                        gui->PushID(static_cast<int>(i) + 1);
                        const std::string traits = Traits(*m.monster);
                        const std::string row    = "    " + Levels(*m.monster) + "  " + m.monster->name + (m.sometimes ? " *" : "");
                        if (gui->Selectable(row.c_str(), w.monster == m.monster))
                            monster = w.monster == m.monster ? nullptr : m.monster;
                        if (gui->IsItemHovered())
                            gui->SetTooltip("%d in the zone%s%s\nAbout %.2f skill each time it goes up%s", m.monster->spawns, traits.empty() ? "" : "\n",
                                traits.c_str(), m.gain / 10.0, m.sometimes ? "\n* Only the higher levels of it raise your skill." : "");
                        gui->PopID();
                    }
                gui->PopID();
            }
        gui->EndChild();
        if (zone != w.zone || monster != w.monster)
        {
            w.zone    = zone;
            w.monster = monster;
            w.Mark(ctx, here);
        }
    }

    // The picked zone's map with the monsters' places on it.
    void SkillupModule::RenderMap(Context& ctx, host::Gui* gui, uint32_t here)
    {
        Impl& w = *impl_;
        if (w.zone == 0 || w.pages.empty())
        {
            w.FreeMap();
            gui->TextColored(ember::Ink(kDim), "%s", w.zone == 0 ? "Pick a zone to see its map." : "The game has no map of this zone.");
            return;
        }
        if ((w.zone == here) != !w.floors.empty() && !w.dots.empty())
            w.Mark(ctx, here); // you zoned in or out: the floors are known only while you're there
        gui->TextColored(ember::Ink(kAmber), "%s", ZoneName(ctx, w.zone).c_str());
        if (w.pages.size() > 1)
        {
            if (cfg::PillButton(gui, "<"))
                w.page = (w.page + w.pages.size() - 1) % w.pages.size();
            gui->SameLine();
            gui->Text("Map %d of %d", static_cast<int>(w.page) + 1, static_cast<int>(w.pages.size()));
            gui->SameLine();
            if (cfg::PillButton(gui, ">"))
                w.page = (w.page + 1) % w.pages.size();
        }
        const zonemap::Page& page = w.pages[w.page];
        if (w.file != page.file)
        {
            // Last frame drew the old picture; nothing this frame has.
            w.FreeMap();
            w.map  = ctx.zoneMaps->Load(ctx, page.file);
            w.file = page.file;
        }
        const ImVec2 at  = gui->GetCursorScreenPos(), room = gui->GetContentRegionAvail();
        const float side = std::floor(std::max(64.0f, std::min(room.x, room.y - 3.0f * gui->GetTextLineHeightWithSpacing())));
        if (w.map.texture != nullptr)
            ui::ImageAt(gui, w.map.texture, at, ImVec2(side, side), ImVec2(0, 0), ImVec2(1, 1), Rgba{1, 1, 1, 1});
        else
            gui->TextColored(ember::Ink(kError), "%s", w.map.why.c_str());

        IDirect3DTexture8* dot = ctx.textures->Under(ctx.resourceDir, "", "dot");
        const float unit = side / zonemap::kPageSize, size = std::max(6.0f, side / 60.0f);
        const auto mark  = [&](float u, float v, float d, const Rgba& c) {
            const ImVec2 c0(at.x + u * unit, at.y + v * unit);
            const float r = d + 2.0f;
            ui::ImageAt(gui, dot, ImVec2(c0.x - r * 0.5f, c0.y - r * 0.5f), ImVec2(r, r), ImVec2(0, 0), ImVec2(1, 1), Rgba{0.04f, 0.05f, 0.10f, 0.85f});
            ui::ImageAt(gui, dot, ImVec2(c0.x - d * 0.5f, c0.y - d * 0.5f), ImVec2(d, d), ImVec2(0, 0), ImVec2(1, 1), c);
        };
        const ImVec2 mouse = gui->GetIO().MousePos;
        const bool over    = gui->IsWindowHovered();
        std::set<std::string> under, squares;
        if (dot == nullptr)
            dot = ctx.white;
        for (size_t i = 0; i < w.dots.size() && dot != nullptr; ++i)
        {
            float u = 0, v = 0;
            const int32_t floor = i < w.floors.size() ? w.floors[i] : -1;
            if ((floor >= 0 && floor != page.floor) || !zonemap::Place(page, w.dots[i].at.x, w.dots[i].at.y, u, v))
                continue;
            const su::Monster& m = *w.dots[i].monster;
            mark(u, v, size, (m.flags & su::Monster::Aggro) != 0 ? Rgba{0.86f, 0.22f, 0.18f, 1.0f} : Rgba{0.36f, 0.83f, 0.49f, 1.0f});
            const std::string square = mapgrid::Square(u, v);
            if (!square.empty())
                squares.insert(square);
            const float dx = mouse.x - (at.x + u * unit), dy = mouse.y - (at.y + v * unit);
            if (over && dx * dx + dy * dy <= size * size)
                under.insert(m.name + "  " + Levels(m) + (square.empty() ? "" : "  " + square));
        }
        // You, where the game says you are.
        auto* ent = ctx.core->GetMemoryManager()->GetEntity();
        if (w.zone == here && ent != nullptr && dot != nullptr)
        {
            const uint32_t me = ctx.core->GetMemoryManager()->GetParty()->GetMemberTargetIndex(0);
            const float x = ent->GetLocalPositionX(me), y = ent->GetLocalPositionY(me);
            const int32_t floor = ctx.zoneMaps->FloorAt(x, y, ent->GetLocalPositionZ(me));
            float u = 0, v = 0;
            if ((floor < 0 || floor == page.floor) && zonemap::Place(page, x, y, u, v))
                mark(u, v, size + 3.0f, Rgba{0.31f, 0.64f, 1.0f, 1.0f});
        }
        gui->SetCursorScreenPos(ImVec2(at.x, at.y + side + 4.0f));
        if (!under.empty())
        {
            std::string tip;
            for (const auto& line : under)
                tip += (tip.empty() ? "" : "\n") + line;
            gui->SetTooltip("%s", tip.c_str());
        }
        if (w.monster != nullptr)
        {
            std::string list;
            for (const auto& s : squares)
                list += (list.empty() ? "" : ", ") + s;
            gui->TextWrapped("%s: %s", w.monster->name.c_str(), list.empty() ? "not on this map" : list.c_str());
        }
        else
            gui->TextColored(ember::Ink(kDim), "Red attacks on sight. Green leaves you alone.");
        if (w.pages.size() > 1 && w.zone != here)
            gui->TextWrapped("This zone has several maps. Until you're there, a place shows on every map it could be on.");
    }
} // namespace farplaneui
