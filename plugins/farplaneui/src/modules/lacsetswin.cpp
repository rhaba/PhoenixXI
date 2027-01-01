/**
 * Farplane UI - LuAshitacast's set editor window (/fpui sets, or "Edit sets" on the LuAshitacast page).
 *
 * Toolbar: which profile, Save / Undo / Redo / Restore, Reload LuAshitacast, and Rag's profile for your job. Left:
 * the sets, grouped by their first word, with a filter, the gear they name that you don't own, and New / From worn /
 * Duplicate / Rename / Delete. Settings > LuAshitacast > Sets opens this window: there is one set editor.
 * Centre: the chosen set as the equipment screen's 4 x 4 grid, its slot buttons (Clear, Displace, Ignore,
 * Unequip), the slot's priority list, and a comparison with another set or what you're wearing. Right: every
 * piece of equipment in the game, filtered, to click or drag into a slot. Above it all, what's wrong with the
 * profile, each with a Fix.
 *
 * Edits change only the text held here (lacedit::History); Save writes it through WriteProfileText, which checks
 * it loads, backs up the character folder and reloads LuAshitacast. The logic is in src/lacedit.cpp.
 */
#include "../modules.hpp"
#include "../cfgui.hpp"
#include "../ember.hpp"
#include "../lacedit.hpp"
#include "../lacsets.hpp"
#include "../luasource.hpp"
#include "common.hpp"
#include "invui.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <unordered_map>

namespace farplaneui
{
    namespace le = lacedit;

    namespace
    {
        // The equipment screen's order, row by row, as luasrc::kSetSlotName indices.
        constexpr int kGrid[16] = {0, 1, 2, 3, 4, 9, 11, 12, 5, 6, 13, 14, 15, 10, 7, 8};
        constexpr const char* kLabel[16] = {"Main",  "Sub",   "Range",     "Ammo",     "Head",      "Body",       "Hands",     "Legs",
                                            "Feet",  "Neck",  "Waist",     "Left ear", "Right ear", "Left ring",  "Right ring", "Back"};
        // Where gear can be equipped from: inventory and the eight wardrobes.
        constexpr uint32_t kBags[]       = {0, 8, 10, 11, 12, 13, 14, 15, 16};
        constexpr const char* kBagName[] = {"Inventory", "Wardrobe", "Wardrobe 2", "Wardrobe 3", "Wardrobe 4",
                                            "Wardrobe 5", "Wardrobe 6", "Wardrobe 7", "Wardrobe 8"};
        constexpr const char* kSortName[] = {"Name", "Level, high first", "Level, low first"};
        constexpr char kPickPayload[]    = "FPUI_LACPICK"; // a uint16_t item id, from the picker to a grid cell
        constexpr uint32_t kLastItemId   = 0x7FFF;         // equipment ids are all below this
        constexpr uint32_t kScanPerFrame = 2000;           // the picker's list is built over a few frames

        const ImVec4 kError(0.95f, 0.45f, 0.40f, 1.0f), kOk(0.55f, 0.82f, 0.62f, 1.0f), kDim(0.60f, 0.60f, 0.63f, 1.0f),
            kIvory(0.93f, 0.91f, 0.86f, 1.0f), kAmber(0.95f, 0.75f, 0.40f, 1.0f);

        auto ReadFile(const std::string& path, std::string& out) -> bool
        {
            std::ifstream f(path, std::ios::binary);
            if (!f)
                return false;
            out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
            return !f.bad();
        }
        auto FileExists(const std::string& path) -> bool
        {
            const DWORD a = ::GetFileAttributesA(path.c_str());
            return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
        }
        auto Base(const std::string& path) -> std::string
        {
            const size_t slash = path.find_last_of("\\/");
            return slash == std::string::npos ? path : path.substr(slash + 1);
        }
        auto Desc(const host::Item* item) -> std::string
        {
            const char* d = item->Description[2] != nullptr && item->Description[2][0] != '\0' ? item->Description[2] : item->Description[0];
            return d != nullptr ? std::string(d) : std::string();
        }
        // The description's first line, cut to fit a row.
        // What is worn now, by slot ("" = nothing): the English name (the default one when there is none), the name
        // LuAshitacast equips by.
        auto EquippedNames(Context& ctx, std::string (&out)[16]) -> bool
        {
            for (auto& s : out)
                s.clear();
            auto* mm  = ctx.core != nullptr ? ctx.core->GetMemoryManager() : nullptr;
            auto* inv = mm != nullptr ? mm->GetInventory() : nullptr;
            auto* res = ctx.core != nullptr ? ctx.core->GetResourceManager() : nullptr;
            if (inv == nullptr || res == nullptr)
                return false;
            for (uint32_t slot = 0; slot < 16; ++slot)
            {
                const auto* e = inv->GetEquippedItem(slot);
                if (e == nullptr || (e->Index & 0xFFu) == 0)
                    continue;
                const auto* it = inv->GetContainerItem((e->Index & 0xFF00u) >> 8, e->Index & 0xFFu);
                if (it == nullptr || it->Id == 0 || it->Id == 0xFFFF)
                    continue;
                if (const host::Item* item = res->GetItemById(it->Id))
                    out[slot] = invui::SetName(item);
            }
            return true;
        }
        auto DescStart(const std::string& d) -> std::string
        {
            std::string s = d.substr(0, d.find_first_of("\r\n"));
            if (s.size() > 44)
                s = s.substr(0, 42) + "...";
            return s;
        }
    } // namespace

    struct LuAshitacastModule::SetsWindow
    {
        bool open{false};
        Rect rect{110.0f, 80.0f, 1240.0f, 700.0f};
        std::string file; // the profile being edited
        le::History history;

        // What the current text holds, listed again whenever it changes.
        std::string listedFor;
        bool listed{false};
        std::vector<lacsets::Entry> entries;
        std::string readOnly;
        std::vector<le::Problem> problems;
        std::vector<std::string> notOwned;

        std::string selected; // set name
        int nth{0};           // which set of that name
        int slot{-1};         // the slot chosen in the grid
        bool details{false};  // its priority list is open
        bool adding{false};   // the next picker click adds to that list
        bool compare{false};
        std::string compareWith; // a set's name; "" = what you're wearing
        char filter[64]{};
        char name[64]{};
        int naming{0}; // 1 New, 2 Rename, 3 Duplicate, 4 New from what I'm wearing
        bool lua{false};          // the set's Lua text box is open
        std::vector<char> luaBuf; // its text (\n newlines), null-terminated, with room to type
        std::string luaFor;       // the set and text the box was filled from: refilled when either changes
        bool showNotOwned{false};
        bool deleteArmed{false}, restoreArmed{false};

        // The game's items: names to items, and what you hold where.
        std::unordered_map<std::string, host::Item*> byName;
        std::unordered_map<uint16_t, uint32_t> held; // id -> bags (bit = container)
        double heldAt{-100.0};
        std::vector<le::PickItem> items;
        uint32_t scanNext{1};
        le::PickFilter pick;
        bool slotOnly{true}; // the picker shows the chosen slot's pieces
        char search[64]{};

        std::string message;
        bool error{false};

        void Say(std::string text, bool isError)
        {
            message = std::move(text);
            error   = isError;
        }
        auto Find(Context& ctx, const std::string& n) -> host::Item*
        {
            if (const auto hit = byName.find(n); hit != byName.end())
                return hit->second;
            auto* res        = ctx.core != nullptr ? ctx.core->GetResourceManager() : nullptr;
            host::Item* item = res != nullptr ? res->GetItemByName(n.c_str(), 2) : nullptr;
            if (item == nullptr && res != nullptr)
                item = res->GetItemByName(n.c_str(), 0);
            byName.emplace(n, item);
            return item;
        }
        auto Have(const host::Item* item) const -> bool { return item != nullptr && held.count(static_cast<uint16_t>(item->Id)) != 0; }
        auto Load(const std::string& path) -> bool
        {
            std::string text;
            if (!ReadFile(path, text))
            {
                Say("Couldn't read " + path + ".", true);
                return false;
            }
            file = path;
            history.Reset(std::move(text));
            listed = false;
            selected.clear();
            slot    = -1;
            details = adding = false;
            return true;
        }
        auto Current(void) const -> const lacsets::Entry*
        {
            int seen = 0;
            for (const auto& e : entries)
                if (_stricmp(e.name.c_str(), selected.c_str()) == 0 && seen++ == nth)
                    return &e;
            return nullptr;
        }
    };

    LuAshitacastModule::LuAshitacastModule(void)  = default;
    LuAshitacastModule::~LuAshitacastModule(void) = default;

    void LuAshitacastModule::OpenSetsWindow(Context& ctx)
    {
        Scan(ctx);
        if (!setsWin_)
            setsWin_ = std::make_unique<SetsWindow>();
        SetsWindow& w = *setsWin_;
        w.open        = true;
        if (!w.file.empty() && w.history.Dirty())
            return; // unsaved edits: keep them
        std::string why;
        std::string path = EditableFile(why);
        if (path.empty())
            for (const auto& p : profiles_)
                if (p.characterFolder && p.autoLoad)
                    path = characterFolder_ + p.file;
        if (path.empty())
            for (const auto& p : profiles_)
                if (p.characterFolder)
                {
                    path = characterFolder_ + p.file;
                    break;
                }
        if (path.empty())
        {
            w.file.clear();
            w.Say(characterFolder_.empty() ? "Log in to a character first." : "No profiles in " + characterFolder_ + ". Make one on the LuAshitacast page.",
                  true);
            return;
        }
        if (w.Load(path))
            w.Say("", false);
    }

    auto LuAshitacastModule::SetsWindowOpen(void) const -> bool { return setsWin_ && setsWin_->open; }

    void LuAshitacastModule::Render(Context& ctx, host::Gui* gui)
    {
        if (setsWin_ && setsWin_->open)
            RenderSetsWindow(ctx, gui);
    }

    void LuAshitacastModule::RenderSetsWindow(Context& ctx, host::Gui* gui)
    {
        SetsWindow& w = *setsWin_;
        mod::Panel p  = mod::BeginPanel(ctx, gui, "##fpui_lac_sets_window", &w.open, false, Rect{}, w.rect, false, 0.97f, true);
        if (!p.open)
        {
            mod::EndPanel(p, &w.rect, false, ctx);
            return;
        }
        const double now = static_cast<double>(::GetTickCount64()) / 1000.0;

        // What you hold, every few seconds (bags change as you trade, buy, sort).
        if (now - w.heldAt > 3.0)
        {
            w.heldAt = now;
            w.held.clear();
            if (auto* inv = ctx.core != nullptr ? ctx.core->GetMemoryManager()->GetInventory() : nullptr)
                for (size_t b = 0; b < std::size(kBags); ++b)
                {
                    const uint32_t max = std::min<uint32_t>(inv->GetContainerCountMax(kBags[b]), 80u);
                    for (uint32_t i = 1; i <= max; ++i)
                        if (const auto* it = inv->GetContainerItem(kBags[b], i); it != nullptr && it->Id != 0 && it->Id != 0xFFFF)
                            w.held[it->Id] |= 1u << b;
                }
            for (auto& it : w.items)
                it.bags = w.held.count(it.id) != 0 ? w.held[it.id] : 0u;
            w.listed = false; // the "don't own" list follows
        }
        // Every piece of equipment, a slice per frame.
        if (w.scanNext <= kLastItemId)
        {
            auto* res = ctx.core != nullptr ? ctx.core->GetResourceManager() : nullptr;
            for (uint32_t n = 0; res != nullptr && n < kScanPerFrame && w.scanNext <= kLastItemId; ++n, ++w.scanNext)
            {
                const host::Item* item = res->GetItemById(w.scanNext);
                if (item == nullptr || item->Slots == 0 || le::IsUnusedItem(invui::SetName(item)))
                    continue;
                le::PickItem pi;
                pi.id    = static_cast<uint16_t>(item->Id);
                pi.name  = invui::SetName(item);
                pi.desc  = Desc(item);
                pi.level = item->Level;
                pi.jobs  = item->Jobs;
                pi.slots = item->Slots;
                pi.bags  = w.held.count(pi.id) != 0 ? w.held[pi.id] : 0u;
                w.items.push_back(std::move(pi));
            }
        }

        // A copy: Restore and a profile switch replace the history mid-frame, and the offsets below are this text's.
        const std::string text = w.history.Text();
        if (!w.listed || w.listedFor != text)
        {
            w.listed    = true;
            w.listedFor = text;
            w.readOnly  = le::ReadOnlyReason(text);
            w.entries   = lacsets::ListEntries(text, lacsets::FindSetsTable(text));
            w.problems  = le::FindProblems(text, [&](const std::string& n) { return w.Find(ctx, n) != nullptr; });
            // The pieces the sets name that you hold nowhere you can equip from.
            w.notOwned.clear();
            for (const auto& e : w.entries)
            {
                const std::string block = text.substr(e.begin, e.end - e.begin);
                for (int s = 0; s < 16; ++s)
                {
                    std::string value;
                    if (luasrc::SlotValueInBlock(block, s, luasrc::kLacSlots, value) != 1)
                        continue;
                    for (const auto& c : le::ParseSlot(value).choices)
                        if (const host::Item* item = le::IsKeyword(c.name) ? nullptr : w.Find(ctx, c.name); item != nullptr && !w.Have(item) &&
                                                                                                             std::find(w.notOwned.begin(), w.notOwned.end(), c.name) == w.notOwned.end())
                            w.notOwned.push_back(c.name);
                }
            }
            std::sort(w.notOwned.begin(), w.notOwned.end());
            if (!w.selected.empty() && w.Current() == nullptr)
                w.selected.clear();
            if (w.selected.empty() && !w.entries.empty())
            {
                w.selected = w.entries.front().name;
                w.nth      = 0;
            }
        }
        // One change per frame, applied at the end, so nothing below reads text it has replaced.
        std::string next;
        bool edited = false;
        auto edit   = [&](std::string t, std::string said) {
            next   = std::move(t);
            edited = true;
            w.Say(std::move(said), false);
        };
        const bool canEdit = w.readOnly.empty() && !w.file.empty();

        // ---- Header and toolbar ----
        cfg::PushFont(gui, cfg::Font::Medium, 15.0f);
        gui->TextColored(ember::Ink(kAmber), "LuAshitacast sets");
        cfg::PopFont(gui);
        gui->SameLine(0.0f, 16.0f);
        {
            std::vector<std::string> files;
            for (const auto& pr : profiles_)
                if (pr.characterFolder)
                    files.push_back(pr.file);
            gui->SetNextItemWidth(200.0f);
            if (gui->BeginCombo("##lacw_profile", w.file.empty() ? "(no profile)" : Base(w.file).c_str()))
            {
                for (const auto& f : files)
                    if (gui->Selectable(f.c_str(), _stricmp(f.c_str(), Base(w.file).c_str()) == 0))
                    {
                        if (w.history.Dirty())
                            w.Say("Save or Restore your changes to " + Base(w.file) + " before opening another profile.", true);
                        else
                            w.Load(characterFolder_ + f);
                    }
                gui->EndCombo();
            }
            ui::Tooltip(gui, ("The profiles in your character folder (" + characterFolder_ + ").").c_str());
        }
        gui->SameLine(0.0f, 10.0f);
        gui->BeginDisabled(!w.history.Dirty() || !canEdit);
        if (cfg::PillButton(gui, "Save", true, 24.0f))
        {
            std::string why;
            if (WriteProfileText(ctx, w.file, w.history.SavedText(), w.history.Text(), why))
            {
                w.history.Saved();
                w.Say("Saved " + Base(w.file) + ". Your folder was backed up first, and LuAshitacast reloaded it.", false);
            }
            else
                w.Say(why, true);
        }
        gui->EndDisabled();
        ui::Tooltip(gui, "Checks the profile loads, backs up your character folder, writes the file and reloads LuAshitacast.");
        gui->SameLine(0.0f, 6.0f);
        gui->BeginDisabled(!w.history.CanUndo());
        if (cfg::PillButton(gui, "Undo", false, 24.0f))
            w.history.Undo();
        gui->EndDisabled();
        gui->SameLine(0.0f, 6.0f);
        gui->BeginDisabled(!w.history.CanRedo());
        if (cfg::PillButton(gui, "Redo", false, 24.0f))
            w.history.Redo();
        gui->EndDisabled();
        gui->SameLine(0.0f, 6.0f);
        gui->BeginDisabled(w.file.empty());
        if (cfg::PillButton(gui, w.restoreArmed ? "Really restore?" : "Restore", false, 24.0f))
        {
            if (w.history.Dirty() && !w.restoreArmed)
                w.restoreArmed = true;
            else
            {
                w.restoreArmed = false;
                const std::string keepSet = w.selected;
                if (w.Load(w.file))
                {
                    w.selected = keepSet;
                    w.Say("Restored " + Base(w.file) + " as it is on disk; your unsaved changes are gone.", false);
                }
            }
        }
        gui->EndDisabled();
        ui::Tooltip(gui, "Throws away the changes you haven't saved and reads the file again. Asks twice when there are any.");
        gui->SameLine(0.0f, 6.0f);
        if (cfg::PillButton(gui, "Reload LuAshitacast", false, 24.0f))
            Send(ctx, "/lac reload");
        ui::Tooltip(gui, "/lac reload: LuAshitacast reads the profile from disk again (saved changes only).");
        gui->SameLine(0.0f, 6.0f);
        if (cfg::PillButton(gui, "Close", false, 24.0f))
            w.open = false;
        if (w.history.Dirty())
        {
            gui->SameLine(0.0f, 12.0f);
            gui->TextColored(ember::Ink(kAmber), "Not saved");
        }
        // Rag's profile for the job you're on: written here when the job has no file, else replaced through the
        // LuAshitacast page's backup and second click (the window never replaces a file by itself).
        if (!job_.empty() && !RagTemplate(ctx).empty())
        {
            const std::string jobFile = job_ + ".lua";
            if (!FileExists(JobFile()))
            {
                if (cfg::PillButton(gui, ("Create " + jobFile + " from Rag's").c_str(), false, 22.0f))
                {
                    if (w.history.Dirty())
                        w.Say("Save or Restore your changes to " + Base(w.file) + " first.", true);
                    else if (CreateRag(ctx, false) && w.Load(JobFile()))
                        w.Say("Wrote Rag's " + jobFile + " and its common\\ files, and loaded it. Settings > LuAshitacast > Before it loads "
                              "lists what to set by hand.",
                              false);
                    else
                        w.Say("Rag's " + jobFile + " couldn't be written: " + note_, true);
                }
                ui::Tooltip(gui, ("Writes Rag's " + job_ + " profile (github.com/yzyii/luashitacast, MIT; made for HorizonXI) as " + jobFile +
                                  " in your character folder, with the common\\ files it loads, and loads it.")
                                     .c_str());
            }
            else
            {
                if (cfg::PillButton(gui, ("Replace " + jobFile + " with Rag's...").c_str(), false, 22.0f))
                {
                    replaceWith_ = Source::Rag;
                    gate_.Warn(JobFile());
                    ctx.openSettingsFor     = this;
                    ctx.openSettingsSection = 0;
                    w.Say("Continue on Settings > LuAshitacast: it backs up your folder, then asks once more before replacing " + jobFile + ".",
                          false);
                }
                ui::Tooltip(gui, ("Opens Settings > LuAshitacast to replace " + jobFile +
                                  " with Rag's profile: your folder is backed up first and it asks twice.")
                                     .c_str());
            }
        }
        if (!w.message.empty())
            gui->TextColored(ember::Ink(w.error ? kError : kOk), "%s", w.message.c_str());
        if (!w.readOnly.empty())
            gui->TextColored(ember::Ink(kAmber), "%s", w.readOnly.c_str());

        // ---- What's wrong with the profile ----
        if (!w.problems.empty())
        {
            gui->TextColored(ember::Ink(kError), "%d problem%s in this profile:", static_cast<int>(w.problems.size()), w.problems.size() == 1 ? "" : "s");
            int shown = 0;
            for (const auto& pr : w.problems)
            {
                if (++shown > 6)
                {
                    gui->TextDisabled("...and %d more. Fix these first.", static_cast<int>(w.problems.size()) - 6);
                    break;
                }
                std::string line;
                switch (pr.kind)
                {
                case le::Problem::Kind::Syntax: line = "The file doesn't load: " + pr.what; break;
                case le::Problem::Kind::UnknownItem:
                    line = pr.set + ", " + kLabel[std::clamp(pr.slot, 0, 15)] + ": no item is called \"" + pr.what + "\".";
                    break;
                case le::Problem::Kind::BadSlot: line = pr.set + ": \"" + pr.what + "\" isn't a slot LuAshitacast reads, so it's ignored."; break;
                case le::Problem::Kind::Duplicate: line = "Two sets are called " + pr.set + "; LuAshitacast keeps only the later one."; break;
                }
                gui->PushID(shown);
                gui->Bullet();
                gui->SameLine();
                gui->TextWrapped("%s", line.c_str());
                if (pr.kind == le::Problem::Kind::Syntax)
                {
                    gui->SameLine();
                    gui->BeginDisabled(!w.history.CanUndo());
                    if (gui->SmallButton("Undo"))
                        w.history.Undo();
                    gui->EndDisabled();
                }
                else if (canEdit)
                {
                    gui->SameLine();
                    std::string fixed;
                    if (gui->SmallButton("Fix") && le::Fix(text, pr, fixed))
                        edit(std::move(fixed), "Fixed: " + pr.fix + ".");
                    if (gui->IsItemHovered())
                        gui->SetTooltip("%s", pr.fix.c_str());
                }
                gui->PopID();
            }
        }

        // ---- Three columns ----
        const float avail  = gui->GetContentRegionAvail().x;
        const float leftW  = 250.0f, rightW = std::max(330.0f, avail * 0.32f);
        const float midW   = std::max(380.0f, avail - leftW - rightW - 16.0f);
        const float paneH  = std::max(300.0f, gui->GetContentRegionAvail().y);
        constexpr ImGuiChildFlags kPane = ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding;
        gui->PushStyleVar(ImGuiStyleVar_ChildRounding, ember::Corner(9.0f));
        gui->PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
        gui->PushStyleColor(ImGuiCol_ChildBg, ToVec4(ember::Themed(0x1a1f38c8)));
        gui->PushStyleColor(ImGuiCol_Border, ToVec4(ember::Themed(0xe6b47946)));

        // Left: sets.
        if (gui->BeginChild("##lacw_sets", ImVec2(leftW, paneH), kPane))
        {
            const std::string hint = "Filter " + std::to_string(w.entries.size()) + " sets";
            gui->SetNextItemWidth(-1.0f);
            gui->InputTextWithHint("##lacw_filter", hint.c_str(), w.filter, sizeof(w.filter));
            const std::string notOwned = "Gear you don't own (" + std::to_string(w.notOwned.size()) + ")";
            if (gui->Selectable(notOwned.c_str(), w.showNotOwned))
                w.showNotOwned = !w.showNotOwned;
            if (w.showNotOwned)
                for (const auto& n : w.notOwned)
                    gui->TextColored(ember::Ink(kError), "  %s", n.c_str());
            gui->Separator();

            // New / Duplicate / Rename / Delete.
            if (canEdit)
            {
                auto start = [&](int kind, const std::string& seed) {
                    w.naming = kind;
                    std::snprintf(w.name, sizeof(w.name), "%s", seed.c_str());
                };
                // The pane is too narrow for all five on one line: a button that would run past its edge (and be
                // cut off, as Delete was) starts the next line instead.
                auto beside = [&](const char* label) {
                    gui->SameLine();
                    const float need = gui->CalcTextSize(label, nullptr, true).x + gui->GetStyle().FramePadding.x * 2.0f;
                    if (gui->GetContentRegionAvail().x < need)
                        gui->NewLine();
                };
                std::vector<std::string> taken;
                for (const auto& e : w.entries)
                    taken.push_back(e.name);
                if (gui->SmallButton("New"))
                    start(1, le::FreeName("NewSet", taken));
                if (gui->IsItemHovered())
                    gui->SetTooltip("An empty set.");
                beside("From worn");
                if (gui->SmallButton("From worn"))
                    start(4, le::FreeName("Worn", taken));
                if (gui->IsItemHovered())
                    gui->SetTooltip("A new set of what you're wearing now.");
                gui->BeginDisabled(w.Current() == nullptr);
                beside("Duplicate");
                if (gui->SmallButton("Duplicate"))
                    start(3, le::FreeName(w.selected + "_Copy", taken));
                beside("Rename");
                if (gui->SmallButton("Rename"))
                    start(2, w.selected.substr(w.selected.rfind('.') == std::string::npos ? 0 : w.selected.rfind('.') + 1));
                const char* deleteLabel = w.deleteArmed ? "Really delete?" : "Delete";
                beside(deleteLabel);
                if (gui->SmallButton(deleteLabel))
                {
                    if (!w.deleteArmed)
                        w.deleteArmed = true;
                    else if (const lacsets::Entry* e = w.Current())
                    {
                        w.deleteArmed = false;
                        edit(lacsets::RemoveEntry(text, *e), "Deleted " + w.selected + " (Undo brings it back).");
                        w.selected.clear();
                    }
                }
                gui->EndDisabled();
                if (w.naming != 0)
                {
                    gui->SetNextItemWidth(-60.0f);
                    const bool enter = gui->InputText("##lacw_name", w.name, sizeof(w.name), ImGuiInputTextFlags_EnterReturnsTrue);
                    gui->SameLine();
                    if (gui->SmallButton("OK") || enter)
                    {
                        const std::string n = w.name;
                        std::string out;
                        const lacsets::Entry* e = w.Current();
                        bool ok                 = false;
                        if (!lacsets::ValidName(n) || n.find('.') != std::string::npos)
                            w.Say("A set name is letters, digits and _, not starting with a digit.", true);
                        else if (std::any_of(taken.begin(), taken.end(), [&](const std::string& t) { return _stricmp(t.c_str(), n.c_str()) == 0; }) &&
                                 w.naming != 2)
                            w.Say("There's already a set called " + n + ".", true);
                        else if (w.naming == 1 || w.naming == 4)
                        {
                            std::string slots[16];
                            if (w.naming == 4 && !EquippedNames(ctx, slots))
                                w.Say("Couldn't read what you're wearing.", true);
                            else
                                ok = lacsets::InsertEntry(text, n, slots, out);
                        }
                        else if (e != nullptr && w.naming == 2)
                            ok = le::RenameSet(text, e->begin, e->end, n, out);
                        else if (e != nullptr && w.naming == 3)
                            ok = le::DuplicateSet(text, e->begin, e->end, n, out);
                        if (ok)
                        {
                            edit(std::move(out), (w.naming == 1 || w.naming == 4 ? "Added " : w.naming == 2 ? "Renamed it " : "Copied it as ") + n + ".");
                            w.selected = n;
                            w.nth      = 0;
                            w.naming   = 0;
                        }
                        else if (w.message.empty() || !w.error)
                            w.Say("That set can't be changed here (it may be inside a group, or written in code).", true);
                    }
                    if (gui->SmallButton("Cancel"))
                        w.naming = 0;
                }
                gui->Separator();
            }

            const std::string filter = w.filter;
            for (int g = 0; g < 5; ++g)
            {
                bool header = false;
                std::unordered_map<std::string, int> seen;
                for (const auto& e : w.entries)
                {
                    std::string lower = e.name;
                    for (char& c : lower)
                        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                    const int nth = seen[lower]++;
                    if (static_cast<int>(le::GroupOf(e.name)) != g)
                        continue;
                    std::string lf = filter;
                    for (char& c : lf)
                        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                    if (!lf.empty() && lower.find(lf) == std::string::npos)
                        continue;
                    if (!header)
                    {
                        header = true;
                        gui->TextColored(ember::Ink(kAmber), "%s", le::kGroupName[g]);
                    }
                    const bool priority = le::UsesPriority(e.name, text.substr(e.begin, e.end - e.begin));
                    const std::string label = "  " + e.name + (priority ? "  [list]" : "") + (nth > 0 ? "  (again)" : "") + "##" + e.name +
                                              std::to_string(nth);
                    if (gui->Selectable(label.c_str(), _stricmp(e.name.c_str(), w.selected.c_str()) == 0 && nth == w.nth))
                    {
                        w.selected    = e.name;
                        w.nth         = nth;
                        w.deleteArmed = false;
                        w.naming      = 0;
                    }
                    if (priority && gui->IsItemHovered())
                        gui->SetTooltip("Uses priority lists: the first piece at or under your level is worn (gFunc.EvaluateLevels).");
                }
            }
            if (w.entries.empty() && w.readOnly.empty() && !w.file.empty())
                gui->TextDisabled("No sets yet. Press New.");
        }
        gui->EndChild();
        gui->SameLine(0.0f, 8.0f);

        // Centre: the set.
        const lacsets::Entry* cur = w.Current();
        std::string block         = cur != nullptr ? text.substr(cur->begin, cur->end - cur->begin) : std::string();
        le::SlotValue values[16];
        bool code = false;
        for (int s = 0; s < 16 && cur != nullptr; ++s)
        {
            std::string v;
            const int r = luasrc::SlotValueInBlock(block, s, luasrc::kLacSlots, v);
            code |= r < 0;
            if (r == 1)
                values[s] = le::ParseSlot(v);
            else
                values[s].ok = true;
        }
        const bool setEditable = canEdit && cur != nullptr && !code;
        auto writeSlot         = [&](int s, const le::SlotValue& v, const std::string& said) {
            std::string out;
            const bool ok = v.choices.empty() ? luasrc::SetSlotInBlock(block, s, "", out, luasrc::kLacSlots)
                                              : luasrc::SetSlotValueInBlock(block, s, le::FormatSlot(v), out, luasrc::kLacSlots);
            if (ok)
                edit(luasrc::ReplaceRange(text, cur->begin, cur->end, out), said);
            else
                w.Say("That slot can't be written here.", true);
        };
        auto place = [&](int s, const std::string& piece) {
            if (!setEditable || s < 0 || s >= 16)
                return;
            le::SlotValue v = values[s];
            if (w.adding && w.details && s == w.slot && v.ok)
            {
                v.choices.push_back(le::Choice{piece, 0, {}});
                v.list = v.choices.size() > 1;
                writeSlot(s, v, "Added " + piece + " to " + kLabel[s] + "'s list.");
                return;
            }
            le::SlotValue one;
            one.ok = true;
            one.choices.push_back(le::Choice{piece, 0, {}});
            writeSlot(s, one, std::string(kLabel[s]) + ": " + piece + ".");
        };

        if (gui->BeginChild("##lacw_set", ImVec2(midW, paneH), kPane))
        {
            if (cur == nullptr)
                gui->TextDisabled(w.file.empty() ? "No profile open." : "Choose a set on the left.");
            else
            {
                cfg::PushFont(gui, cfg::Font::Medium, 15.0f);
                gui->TextColored(ember::Ink(kIvory), "%s", cur->name.c_str());
                cfg::PopFont(gui);
                gui->SameLine(0.0f, 14.0f);
                // /lac set equips what LuAshitacast loaded: this file, saved.
                const bool loadedHere = report_ && !report_->profilePath.empty() && _stricmp(report_->profilePath.c_str(), w.file.c_str()) == 0;
                gui->BeginDisabled(!loadedHere || w.history.Dirty() || lac::EquipSetCommand(cur->name).empty());
                if (gui->SmallButton("Equip"))
                    Send(ctx, lac::EquipSetCommand(cur->name));
                gui->EndDisabled();
                if (gui->IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    gui->SetTooltip("%s", loadedHere ? (w.history.Dirty() ? "Save first: LuAshitacast equips the set as saved."
                                                                          : "/lac set: puts the set on (LuAshitacast holds it for 3 seconds).")
                                                     : "This file isn't the profile LuAshitacast has loaded.");
                gui->SameLine();
                gui->Checkbox("Lua", &w.lua);
                if (gui->IsItemHovered())
                    gui->SetTooltip("The set as it's written in the file, to edit by hand.");
                gui->SameLine();
                gui->Checkbox("Compare", &w.compare);
                if (w.compare)
                {
                    gui->SameLine();
                    gui->SetNextItemWidth(180.0f);
                    if (gui->BeginCombo("##lacw_cmp", w.compareWith.empty() ? "What I'm wearing" : w.compareWith.c_str()))
                    {
                        if (gui->Selectable("What I'm wearing", w.compareWith.empty()))
                            w.compareWith.clear();
                        for (const auto& e : w.entries)
                            if (gui->Selectable(e.name.c_str(), e.name == w.compareWith))
                                w.compareWith = e.name;
                        gui->EndCombo();
                    }
                }
                if (code)
                    gui->TextColored(ember::Ink(kAmber), "This set is built in code (not a plain table), so it's shown here but not changed.");

                // The other side of the comparison: first pieces only.
                std::string other[16];
                bool haveOther = false;
                if (w.compare)
                {
                    if (w.compareWith.empty())
                        haveOther = EquippedNames(ctx, other);
                    else
                    {
                        lacsets::Entry oe;
                        if (lacsets::FindSet(text, w.compareWith, oe))
                        {
                            haveOther                  = true;
                            const std::string oblock   = text.substr(oe.begin, oe.end - oe.begin);
                            for (int s = 0; s < 16; ++s)
                            {
                                std::string v;
                                if (luasrc::SlotValueInBlock(oblock, s, luasrc::kLacSlots, v) == 1)
                                {
                                    const auto ov = le::ParseSlot(v);
                                    other[s]      = ov.ok && !ov.choices.empty() ? ov.choices[0].name : v;
                                }
                            }
                        }
                    }
                }

                // The grid.
                const bool em    = ember::On();
                const auto& t    = ember::T();
                const float cell = em ? t.S(48.0f) : 44.0f, gap = em ? t.S(t.cellGap) : 3.0f;
                const ImVec2 o   = gui->GetCursorScreenPos();
                for (int k = 0; k < 16; ++k)
                {
                    const int s = kGrid[k];
                    const le::SlotValue& v = values[s];
                    const std::string first = v.ok && !v.choices.empty() ? v.choices[0].name : std::string();
                    const bool keyword      = !first.empty() && le::IsKeyword(first);
                    host::Item* item        = first.empty() || keyword ? nullptr : w.Find(ctx, first);
                    const bool have         = w.Have(item);
                    const ImVec2 pos(o.x + static_cast<float>(k % 4) * (cell + gap), o.y + static_cast<float>(k / 4) * (cell + gap));
                    if (em)
                        ember::Slot(ctx, gui, pos, cell, !first.empty());
                    else if (ctx.white != nullptr)
                        ui::ImageAt(gui, ctx.white, pos, ImVec2(cell, cell), ImVec2(0, 0), ImVec2(1, 1), art::navy, 0.9f);
                    IDirect3DTexture8* tex = item != nullptr && item->ImageSize > 0 && item->ImageSize <= sizeof(item->Bitmap)
                                                 ? ctx.textures->Memory(item->Id, item->Bitmap, item->ImageSize)
                                                 : nullptr;
                    const float in = 4.0f;
                    if (tex != nullptr)
                        ui::ImageAt(gui, tex, ImVec2(pos.x + in, pos.y + in), ImVec2(cell - 2 * in, cell - 2 * in), ImVec2(0, 0), ImVec2(1, 1),
                                    Rgba{1, 1, 1, 1}, have ? 1.0f : 0.45f);
                    // Words on a cell are text items placed over it (the plugin draws through the GUI manager, not a draw list).
                    auto word = [&](const ImVec2& at, const ImVec4& color, const std::string& s) {
                        gui->SetCursorScreenPos(at);
                        gui->TextColored(ember::Ink(color), "%s", s.c_str());
                    };
                    if (keyword)
                        word(ImVec2(pos.x + 4, pos.y + cell * 0.32f), kAmber, first.substr(0, 6));
                    if (!v.ok)
                        word(ImVec2(pos.x + 4, pos.y + cell * 0.32f), kDim, "code");
                    if (!first.empty() && !keyword && !have)
                        ember::RoundRect(gui, pos, ImVec2(cell, cell), Rgba{0, 0, 0, 0}, Rgba{0.95f, 0.45f, 0.40f, 0.9f}, 3.0f, 1.5f);
                    if (v.list && v.choices.size() > 1)
                    {
                        // The list's length, in the corner.
                        ember::RoundRect(gui, ImVec2(pos.x + cell - 15, pos.y + 1), ImVec2(14, 14), ember::Light() ? ember::T().glass : Rgba{0.12f, 0.09f, 0.07f, 0.86f}, Rgba{0, 0, 0, 0}, 3.0f, 0.0f);
                        word(ImVec2(pos.x + cell - 12, pos.y), kAmber, std::to_string(v.choices.size()));
                    }
                    const bool differs = haveOther && _stricmp(other[s].c_str(), first.c_str()) != 0;
                    if (differs)
                        ember::RoundRect(gui, ImVec2(pos.x - 2, pos.y - 2), ImVec2(cell + 4, cell + 4), Rgba{0, 0, 0, 0}, Rgba{0.95f, 0.75f, 0.40f, 0.9f}, 4.0f,
                                         1.5f);
                    if (s == w.slot)
                        ember::RoundRect(gui, pos, ImVec2(cell, cell), Rgba{1.0f, 0.85f, 0.5f, 0.12f}, Rgba{1.0f, 0.85f, 0.5f, 1.0f}, 3.0f, 2.0f);
                    gui->SetCursorScreenPos(pos);
                    gui->PushID(k);
                    if (gui->InvisibleButton("##cell", ImVec2(cell, cell)))
                    {
                        w.slot    = s;
                        w.adding  = false;
                        w.details = v.list;
                    }
                    if (gui->IsItemHovered())
                    {
                        std::string tip = std::string(kLabel[s]) + ": " + (first.empty() ? "nothing set" : first);
                        if (v.list && v.choices.size() > 1)
                            tip += "\nA priority list of " + std::to_string(v.choices.size()) + ".";
                        if (!first.empty() && !keyword)
                            tip += item == nullptr ? "\nNo item has this name." : have ? "\nYou have it." : "\nYou don't have it.";
                        if (differs)
                            tip += "\nThe other side: " + (other[s].empty() ? std::string("nothing") : other[s]);
                        tip += "\nClick to choose this slot; drop a piece here to set it.";
                        gui->SetTooltip("%s", tip.c_str());
                    }
                    if (setEditable && gui->BeginDragDropTarget())
                    {
                        if (const ImGuiPayload* pl = gui->AcceptDragDropPayload(kPickPayload); pl != nullptr && pl->DataSize == static_cast<int>(sizeof(uint16_t)))
                        {
                            const uint16_t id = *static_cast<const uint16_t*>(pl->Data);
                            auto* res         = ctx.core != nullptr ? ctx.core->GetResourceManager() : nullptr;
                            if (const host::Item* it = res != nullptr ? res->GetItemById(id) : nullptr)
                                place(s, invui::SetName(it));
                        }
                        gui->EndDragDropTarget();
                    }
                    host::Item* dropped = nullptr;
                    if (setEditable && invui::AcceptSetDrop(ctx, gui, static_cast<uint32_t>(s), &dropped))
                        place(s, invui::SetName(dropped));
                    gui->PopID();
                }
                gui->SetCursorScreenPos(ImVec2(o.x, o.y + 4.0f * (cell + gap) + 4.0f));
                gui->Dummy(ImVec2(0, 0));

                // The chosen slot.
                if (w.slot >= 0 && w.slot < 16)
                {
                    const int s = w.slot;
                    le::SlotValue v = values[s];
                    gui->TextColored(ember::Ink(kAmber), "%s", kLabel[s]);
                    gui->SameLine();
                    gui->TextDisabled("%s", v.choices.empty() ? "(not in this set: LuAshitacast leaves it as it is)" : "");
                    gui->BeginDisabled(!setEditable || !v.ok);
                    if (gui->SmallButton("Clear"))
                        writeSlot(s, le::SlotValue{true, false, {}}, std::string(kLabel[s]) + " cleared.");
                    if (gui->IsItemHovered())
                        gui->SetTooltip("Takes the slot out of the set: LuAshitacast leaves what you wear there alone.");
                    const struct
                    {
                        const char* label;
                        const char* word;
                        const char* tip;
                    } kWords[] = {
                        {"Displace", "displaced", "displaced: this set empties the slot by itself (ammo with a ranged weapon, a cloak's head)."},
                        {"Ignore", "ignore", "ignore: nothing is equipped here, even if a set earlier in the swap names something."},
                        {"Unequip", "remove", "remove: takes off what you wear in this slot."},
                    };
                    for (const auto& kw : kWords)
                    {
                        gui->SameLine();
                        if (gui->SmallButton(kw.label))
                        {
                            le::SlotValue one{true, false, {le::Choice{kw.word, 0, {}}}};
                            writeSlot(s, one, std::string(kLabel[s]) + ": " + kw.word + ".");
                        }
                        if (gui->IsItemHovered())
                            gui->SetTooltip("%s", kw.tip);
                    }
                    gui->SameLine();
                    if (gui->SmallButton("Use worn"))
                    {
                        std::string worn[16];
                        if (!EquippedNames(ctx, worn) || worn[s].empty())
                            w.Say(std::string("You're wearing nothing in ") + kLabel[s] + ".", true);
                        else
                            writeSlot(s, le::SlotValue{true, false, {le::Choice{worn[s], 0, {}}}}, std::string(kLabel[s]) + ": " + worn[s] + ".");
                    }
                    if (gui->IsItemHovered())
                        gui->SetTooltip("Puts what you're wearing in this slot into the set.");
                    gui->SameLine();
                    if (gui->SmallButton(w.details ? "Close details" : "Priority list"))
                    {
                        w.details = !w.details;
                        w.adding  = false;
                    }
                    gui->EndDisabled();

                    // The priority list: the first piece at or under your level is the one worn.
                    if (w.details && v.ok)
                    {
                        gui->Separator();
                        gui->TextDisabled("Worn: the first piece at or under your level (the profile must call gFunc.EvaluateLevels).");
                        for (size_t n = 0; n < v.choices.size(); ++n)
                        {
                            const le::Choice& c = v.choices[n];
                            const host::Item* item = le::IsKeyword(c.name) ? nullptr : w.Find(ctx, c.name);
                            const int level        = c.level > 0 ? c.level : item != nullptr ? item->Level : 0;
                            gui->PushID(static_cast<int>(n));
                            gui->TextColored(ember::Ink(item == nullptr ? kDim : w.Have(item) ? kIvory : kError), "[%2d] %s", level, c.name.c_str());
                            gui->SameLine(midW - 170.0f);
                            gui->BeginDisabled(!setEditable);
                            if (gui->SmallButton("Up") && n > 0)
                            {
                                std::swap(v.choices[n], v.choices[n - 1]);
                                writeSlot(s, v, "Moved " + v.choices[n - 1].name + " up.");
                            }
                            gui->SameLine();
                            if (gui->SmallButton("Down") && n + 1 < v.choices.size())
                            {
                                std::swap(v.choices[n], v.choices[n + 1]);
                                writeSlot(s, v, "Moved " + v.choices[n + 1].name + " down.");
                            }
                            gui->SameLine();
                            if (gui->SmallButton("Remove"))
                            {
                                const std::string gone = v.choices[n].name;
                                v.choices.erase(v.choices.begin() + static_cast<std::ptrdiff_t>(n));
                                v.list = v.choices.size() > 1;
                                writeSlot(s, v, "Took " + gone + " out of the list.");
                            }
                            gui->EndDisabled();
                            gui->PopID();
                            if (edited)
                                break;
                        }
                        gui->BeginDisabled(!setEditable);
                        if (gui->SmallButton(w.adding ? "Adding: click a piece on the right" : "Add item"))
                            w.adding = !w.adding;
                        gui->EndDisabled();
                    }
                }
                else
                    gui->TextDisabled("Click a slot in the grid to change it.");
                if (setEditable && gui->SmallButton("Use everything I'm wearing"))
                {
                    std::string worn[16], out = block;
                    bool ok = EquippedNames(ctx, worn);
                    for (int s = 0; ok && s < 16; ++s)
                        if (!worn[s].empty())
                            ok = luasrc::SetSlotInBlock(out, s, worn[s], out, luasrc::kLacSlots);
                    if (ok)
                        edit(luasrc::ReplaceRange(text, cur->begin, cur->end, out), "Put what you're wearing into " + cur->name + ".");
                    else
                        w.Say("Couldn't read what you're wearing.", true);
                }
                if (gui->IsItemHovered())
                    gui->SetTooltip("Every slot you have something on in gets that piece; the others stay as they are.");

                // The set's Lua, to edit by hand. Apply puts it back into the text held here (Save writes the file).
                if (w.lua)
                {
                    const std::string key = cur->name + '\x01' + block;
                    const bool crlf       = text.find("\r\n") != std::string::npos;
                    if (w.luaFor != key)
                    {
                        std::string shown;
                        if (!luasrc::BlockForEditor(block, crlf, shown))
                            w.Say("This set has characters the text box can't keep (not UTF-8); edit it in the file.", true);
                        w.luaFor = key;
                        w.luaBuf.assign(shown.begin(), shown.end());
                        w.luaBuf.resize(shown.size() + 16384, '\0'); // room to type, always null-terminated
                    }
                    gui->Separator();
                    gui->InputTextMultiline("##lacw_lua", w.luaBuf.data(), w.luaBuf.size(), ImVec2(-1.0f, 180.0f),
                                            ImGuiInputTextFlags_AllowTabInput | (canEdit ? 0 : ImGuiInputTextFlags_ReadOnly));
                    gui->BeginDisabled(!canEdit);
                    if (gui->SmallButton("Apply"))
                    {
                        const std::string typed = luasrc::BlockFromEditor(w.luaBuf.data(), crlf);
                        edit(luasrc::ReplaceRange(text, cur->begin, cur->end, typed), "Applied your Lua to " + cur->name +
                                                                                           " (Save to write it; problems show above).");
                        w.luaFor.clear();
                    }
                    gui->EndDisabled();
                    gui->SameLine();
                    if (gui->SmallButton("Revert"))
                        w.luaFor.clear();
                }

                if (haveOther)
                {
                    gui->Separator();
                    gui->TextColored(ember::Ink(kAmber), "Differences from %s", w.compareWith.empty() ? "what you're wearing" : w.compareWith.c_str());
                    int diffs = 0;
                    for (const int s : kGrid)
                    {
                        const std::string first = values[s].ok && !values[s].choices.empty() ? values[s].choices[0].name : std::string();
                        if (_stricmp(first.c_str(), other[s].c_str()) == 0)
                            continue;
                        ++diffs;
                        gui->Text("%-10s %s  ->  %s", kLabel[s], first.empty() ? "-" : first.c_str(), other[s].empty() ? "-" : other[s].c_str());
                    }
                    if (diffs == 0)
                        gui->TextDisabled("None.");
                }
            }
        }
        gui->EndChild();
        gui->SameLine(0.0f, 8.0f);

        // Right: the item picker.
        if (gui->BeginChild("##lacw_pick", ImVec2(0.0f, paneH), kPane))
        {
            le::PickFilter& f = w.pick;
            gui->SetNextItemWidth(120.0f);
            const char* bagLabel = f.bag < 0 ? "All bags" : kBagName[std::clamp(f.bag, 0, 8)];
            if (gui->BeginCombo("##lacw_bag", bagLabel))
            {
                if (gui->Selectable("All bags", f.bag < 0))
                    f.bag = -1;
                for (int b = 0; b < 9; ++b)
                    if (gui->Selectable(kBagName[b], f.bag == b))
                        f.bag = b;
                gui->EndCombo();
            }
            gui->SameLine();
            int ownedPick = f.owned ? 1 : 0;
            gui->SetNextItemWidth(100.0f);
            if (gui->BeginCombo("##lacw_owned", ownedPick != 0 ? "Owned" : "All items"))
            {
                if (gui->Selectable("All items", ownedPick == 0))
                    f.owned = false;
                if (gui->Selectable("Owned", ownedPick != 0))
                    f.owned = true;
                gui->EndCombo();
            }
            gui->SameLine();
            gui->SetNextItemWidth(-1.0f);
            if (gui->BeginCombo("##lacw_job", f.job == 0 ? "Any job" : mod::JobAbbrev(static_cast<uint8_t>(f.job))))
            {
                if (gui->Selectable("Any job", f.job == 0))
                    f.job = 0;
                for (int j = 1; j <= 22; ++j)
                    if (gui->Selectable(mod::JobAbbrev(static_cast<uint8_t>(j)), f.job == j))
                        f.job = j;
                gui->EndCombo();
            }
            gui->TextDisabled("Level");
            gui->SameLine();
            gui->SetNextItemWidth(70.0f);
            gui->InputInt("##lacw_min", &f.minLevel, 0, 0);
            gui->SameLine();
            gui->TextDisabled("to");
            gui->SameLine();
            gui->SetNextItemWidth(70.0f);
            gui->InputInt("##lacw_max", &f.maxLevel, 0, 0);
            f.minLevel = std::clamp(f.minLevel, 0, 99);
            f.maxLevel = std::clamp(f.maxLevel, f.minLevel, 99);
            gui->SameLine();
            gui->SetNextItemWidth(-1.0f);
            if (gui->BeginCombo("##lacw_sort", kSortName[static_cast<int>(f.sort)]))
            {
                for (int k = 0; k < 3; ++k)
                    if (gui->Selectable(kSortName[k], static_cast<int>(f.sort) == k))
                        f.sort = static_cast<le::Sort>(k);
                gui->EndCombo();
            }
            gui->SetNextItemWidth(-1.0f);
            gui->InputTextWithHint("##lacw_search", "Search names and descriptions", w.search, sizeof(w.search));
            f.text = w.search;
            if (w.slot >= 0)
            {
                const std::string only = std::string("Only ") + kLabel[w.slot] + " pieces";
                gui->Checkbox(only.c_str(), &w.slotOnly);
            }
            f.slot = w.slotOnly ? w.slot : -1;

            const auto rows = le::Filter(w.items, f);
            if (w.scanNext <= kLastItemId)
                gui->TextDisabled("Reading the item list... %d pieces so far", static_cast<int>(w.items.size()));
            else
                gui->TextDisabled("%d pieces", static_cast<int>(rows.size()));
            constexpr size_t kMaxRows = 400;
            if (gui->BeginChild("##lacw_rows", ImVec2(0, 0)))
            {
                auto* res = ctx.core != nullptr ? ctx.core->GetResourceManager() : nullptr;
                for (size_t r = 0; r < rows.size() && r < kMaxRows; ++r)
                {
                    const le::PickItem& it = w.items[rows[r]];
                    const host::Item* item = res != nullptr ? res->GetItemById(it.id) : nullptr;
                    gui->PushID(static_cast<int>(it.id));
                    const ImVec2 at = gui->GetCursorScreenPos();
                    IDirect3DTexture8* tex = item != nullptr && item->ImageSize > 0 && item->ImageSize <= sizeof(item->Bitmap)
                                                 ? ctx.textures->Memory(item->Id, item->Bitmap, item->ImageSize)
                                                 : nullptr;
                    const std::string label = "[" + std::to_string(it.level) + "]      " + it.name + "   " + DescStart(it.desc);
                    gui->PushStyleColor(ImGuiCol_Text, ember::Ink(it.bags != 0 ? kIvory : kDim));
                    const bool clicked = gui->Selectable(label.c_str(), false, ImGuiSelectableFlags_None, ImVec2(0, 20.0f));
                    gui->PopStyleColor();
                    if (tex != nullptr)
                        ui::ImageAt(gui, tex, ImVec2(at.x + gui->CalcTextSize(("[" + std::to_string(it.level) + "] ").c_str()).x, at.y + 1), ImVec2(18, 18),
                                    ImVec2(0, 0), ImVec2(1, 1), Rgba{1, 1, 1, 1}, 1.0f);
                    if (gui->IsItemHovered())
                        gui->SetTooltip("%s  (level %d)%s\n\n%s\n\nClick to put it in the chosen slot, or drag it onto one.", it.name.c_str(), it.level,
                                        it.bags != 0 ? "  - you have it" : "", it.desc.c_str());
                    if (gui->BeginDragDropSource(ImGuiDragDropFlags_None))
                    {
                        gui->SetDragDropPayload(kPickPayload, &it.id, sizeof(it.id));
                        gui->Text("%s", it.name.c_str());
                        gui->EndDragDropSource();
                    }
                    if (clicked)
                    {
                        int s = w.slot;
                        if (s < 0 || (it.slots & (1u << s)) == 0)
                            for (s = 0; s < 16 && (it.slots & (1u << s)) == 0; ++s)
                            {
                            }
                        if (s >= 16)
                            w.Say(it.name + " doesn't go in any slot.", true);
                        else if (cur == nullptr)
                            w.Say("Choose a set first.", true);
                        else
                        {
                            if (w.slot != s)
                                w.adding = false;
                            w.slot = s;
                            place(s, it.name);
                        }
                    }
                    gui->PopID();
                }
                if (rows.size() > kMaxRows)
                    gui->TextDisabled("%d more: narrow the search.", static_cast<int>(rows.size() - kMaxRows));
            }
            gui->EndChild();
        }
        gui->EndChild();
        gui->PopStyleColor(2);
        gui->PopStyleVar(2);

        if (edited)
            w.history.Edit(std::move(next));
        mod::EndPanel(p, &w.rect, false, ctx);
    }
} // namespace farplaneui
