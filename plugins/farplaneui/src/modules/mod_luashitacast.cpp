/**
 * Farplane UI - LuAshitacast, managed from Settings > LuAshitacast.
 *
 * LuAshitacast (ThornyFFXI, MIT) is its own Ashita addon. This page doesn't bundle or run it: it sends its /lac
 * commands and asks it for its state by running FarplaneUI's probe inside it (`/lac exec dofile(...)`,
 * assets\luashitacast\probe.lua), which raises the plugin event lac::kReportEvent. The probe is sent only on
 * demand (page opened, Check again, after a command from this page, after LuAshitacast loads a profile), so a
 * missing LuAshitacast costs one unanswered command, not one a frame.
 */
#include "../modules.hpp"
#include "../cfgui.hpp"
#include "../ember.hpp"
#include "../luasource.hpp"
#include "../lacsets.hpp"
#include "common.hpp"

#include <fstream>
#include <iterator>
#include <shellapi.h>
#include <sstream>

namespace farplaneui
{
    namespace
    {
        // How long the probe's report may take: the command runs on a later frame, inside LuAshitacast.
        constexpr double kReplyWait = 2.0;
        // A second click on Naked within this many seconds takes everything off.
        constexpr double kNakedConfirm = 4.0;

        auto Now(void) -> double { return static_cast<double>(::GetTickCount64()) / 1000.0; }

        auto Install(host::Core* core) -> std::string
        {
            std::string dir = core != nullptr && core->GetInstallPath() != nullptr ? core->GetInstallPath() : "";
            while (!dir.empty() && (dir.back() == '\\' || dir.back() == '/'))
                dir.pop_back();
            return dir.empty() ? std::string() : dir + "\\";
        }

        auto FileExists(const std::string& path) -> bool
        {
            const DWORD a = ::GetFileAttributesA(path.c_str());
            return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
        }
        auto FolderExists(const std::string& path) -> bool
        {
            const DWORD a = ::GetFileAttributesA(path.c_str());
            return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
        }

        // The .lua file names directly in `folder` (trailing backslash).
        auto LuaFiles(const std::string& folder) -> std::vector<std::string>
        {
            std::vector<std::string> out;
            if (folder.empty())
                return out;
            WIN32_FIND_DATAA fd{};
            const HANDLE h = ::FindFirstFileA((folder + "*.lua").c_str(), &fd);
            if (h == INVALID_HANDLE_VALUE)
                return out;
            do
            {
                if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
                    out.emplace_back(fd.cFileName);
            } while (::FindNextFileA(h, &fd) != 0);
            ::FindClose(h);
            return out;
        }

        // The start of luashitacast.lua, where addon.version is set.
        auto ReadHead(const std::string& path) -> std::string
        {
            constexpr std::streamsize kHead = 4096;
            std::ifstream f(path, std::ios::binary);
            std::string text(static_cast<size_t>(kHead), '\0');
            f.read(text.data(), kHead);
            text.resize(static_cast<size_t>(std::max<std::streamsize>(0, f.gcount())));
            return text;
        }

        void OpenFolder(const std::string& folder)
        {
            ::ShellExecuteA(nullptr, "open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }

        auto LocalStamp(void) -> lacfiles::Stamp
        {
            SYSTEMTIME t{};
            ::GetLocalTime(&t);
            return lacfiles::Stamp{t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond};
        }

        // "changed 2026-12-02" for a file, "" when it can't be read.
        auto Changed(const std::string& path) -> std::string
        {
            WIN32_FILE_ATTRIBUTE_DATA a{};
            SYSTEMTIME utc{}, local{};
            if (!::GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &a) || !::FileTimeToSystemTime(&a.ftLastWriteTime, &utc) ||
                !::SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local))
                return {};
            char buf[32]{};
            ::sprintf_s(buf, "changed %04u-%02u-%02u", local.wYear, local.wMonth, local.wDay);
            return buf;
        }

        // Set names the starter profile equips (assets\luashitacast\starter.lua), for "Save what I'm wearing as".
        constexpr const char* kStarterSets[] = {"Idle", "TP", "Resting", "Precast", "Midcast", "WS", "Ability", "Ranged"};
        constexpr double kRestoreConfirm = 6.0;
    } // namespace

    void LuAshitacastModule::SetNote(std::string text, bool error)
    {
        note_        = std::move(text);
        noteIsError_ = error;
    }

    // Finds the addon and both profile folders (LuAshitacast's state.lua: config\addons\luashitacast\<Name>_<id>\ for
    // the character, config\addons\luashitacast\ above it).
    void LuAshitacastModule::Scan(Context& ctx)
    {
        const std::string root = Install(ctx.core);
        const std::string addon = root + "addons\\luashitacast\\luashitacast.lua";
        installed_   = !root.empty() && FileExists(addon);
        fileVersion_ = installed_ ? lac::AddonVersion(ReadHead(addon)) : std::string();
        profileRoot_ = root.empty() ? std::string() : root + "config\\addons\\luashitacast\\";

        std::string player, job;
        characterFolder_.clear();
        auto* mm = ctx.core != nullptr ? ctx.core->GetMemoryManager() : nullptr;
        auto* party = mm != nullptr ? mm->GetParty() : nullptr;
        if (party != nullptr && party->GetMemberIsActive(0) != 0 && party->GetMemberName(0) != nullptr && party->GetMemberName(0)[0] != '\0')
        {
            player = party->GetMemberName(0);
            job    = mod::JobAbbrev(mm->GetPlayer()->GetMainJob());
            playerFolder_    = player + "_" + std::to_string(party->GetMemberServerId(0));
            characterFolder_ = profileRoot_ + playerFolder_ + "\\";
        }
        player_     = player;
        job_        = job;
        backupRoot_ = characterFolder_.empty() ? std::string() : root + "config\\farplaneui\\luashitacast-backups\\" + playerFolder_ + "\\";
        backups_    = backupRoot_.empty() ? std::vector<lacfiles::BackupInfo>() : lacfiles::ListBackups(backupRoot_);
        backupPick_ = std::clamp(backupPick_, 0, std::max(0, static_cast<int>(backups_.size()) - 1));
        const std::string keep = pick_ >= 0 && static_cast<size_t>(pick_) < profiles_.size() ? profiles_[static_cast<size_t>(pick_)].file : "";
        profiles_ = lac::ListProfiles(LuaFiles(characterFolder_), LuaFiles(profileRoot_), player, job);
        pick_     = 0;
        for (size_t i = 0; i < profiles_.size(); ++i)
            if (keep.empty() ? profiles_[i].autoLoad : profiles_[i].file == keep)
            {
                pick_ = static_cast<int>(i);
                break;
            }
    }

    void LuAshitacastModule::Ask(Context& ctx)
    {
        if (!installed_ || ctx.core == nullptr)
            return;
        const std::string probe = ctx.resourceDir + "luashitacast\\probe.lua";
        if (!FileExists(probe))
        {
            SetNote("FarplaneUI's probe is missing: copy assets\\luashitacast\\ to " + ctx.resourceDir + "luashitacast\\.", true);
            return;
        }
        const std::string command = lac::ProbeCommand(probe);
        if (command.empty())
        {
            SetNote("FarplaneUI's install path can't be passed to LuAshitacast: " + probe, true);
            return;
        }
        ctx.core->GetChatManager()->QueueCommand(-1, command.c_str());
        answer_  = Answer::Waiting;
        askedAt_ = Now();
    }

    // A /lac command, then the probe: Ashita runs queued commands in order, so the report shows the result.
    void LuAshitacastModule::Send(Context& ctx, const std::string& command)
    {
        if (command.empty() || ctx.core == nullptr)
            return;
        ctx.core->GetChatManager()->QueueCommand(-1, command.c_str());
        Ask(ctx);
    }

    void LuAshitacastModule::Frame(Context& ctx)
    {
        if (!(ctx.settingsOpen && ctx.settingsModule == this))
            pageOpen_ = false;
        if (!ctx.settingsOpen && !SetsWindowOpen() && !editBackupFile_.empty())
        {
            // The next change after the set editor opens again backs the folder up again.
            editBackup_ = lacfiles::BackupResult{};
            editBackupFile_.clear();
        }
        if (answer_ == Answer::Waiting && Now() - askedAt_ > kReplyWait)
        {
            answer_ = Answer::Silent;
            report_.reset();
        }
        ctx.luAshitacastActive = answer_ == Answer::Answered && report_.has_value() && report_->profileLoaded;
    }

    void LuAshitacastModule::PluginEvent(Context&, const char* name, const void* data, uint32_t size)
    {
        if (std::strcmp(name, lac::kReportEvent) == 0)
        {
            if (data == nullptr || size > lac::kMaxReportBytes)
            {
                SetNote("LuAshitacast's report was empty or too large; ignored.", true);
                return;
            }
            auto report = lac::ParseReport(std::string_view(static_cast<const char*>(data), size));
            if (!report)
            {
                SetNote("LuAshitacast's report couldn't be read: is resources\\farplaneui\\luashitacast\\probe.lua from this FarplaneUI?", true);
                return;
            }
            report_ = std::move(report);
            answer_ = Answer::Answered;
        }
        else if (std::strcmp(name, lac::kUnloadingEvent) == 0)
        {
            report_.reset();
            answer_ = Answer::Silent;
            SetNote("LuAshitacast unloaded itself.", false);
        }
    }

    // LuAshitacast's own lines: a profile it loaded (also on a job change) brings a new report; errors are shown.
    // Never blocks the line.
    auto LuAshitacastModule::IncomingText(Context& ctx, int32_t, const char* message, bool) -> bool
    {
        if (message == nullptr)
            return false;
        const lac::ChatLine line = lac::ReadChatLine(message);
        switch (line.kind)
        {
        case lac::ChatKind::Loaded:
            SetNote("Loaded " + line.detail + ".", false);
            Scan(ctx); // a new file (/lac newlua) or another job
            Ask(ctx);
            break;
        case lac::ChatKind::Unloaded:
            SetNote("Profile unloaded.", false);
            Ask(ctx);
            break;
        case lac::ChatKind::LoadFailed:
            SetNote("Couldn't load " + line.detail + ": the error is in the chat log.", true);
            Ask(ctx);
            break;
        case lac::ChatKind::NotFound:
            SetNote("No profile matches " + line.detail + ".", true);
            NoProfile(ctx, line.detail);
            break;
        case lac::ChatKind::ProfileError:
            SetNote(line.detail, true);
            break;
        case lac::ChatKind::None:
        case lac::ChatKind::Other:
            break;
        }
        return false;
    }

    auto LuAshitacastModule::Command(Context& ctx, const std::vector<std::string>& args) -> bool
    {
        const std::string sub = args.empty() ? "status" : args[0];
        if (sub == "sets" || sub == "editor") // the set editor window (/fpui sets)
        {
            OpenSetsWindow(ctx);
            return true;
        }
        if (sub == "refresh")
        {
            Scan(ctx);
            if (!installed_)
                ctx.Print("LuAshitacast isn't in addons\\luashitacast\\.");
            Ask(ctx);
            return true;
        }
        if (sub != "status")
        {
            ctx.Print("Usage: /fpui luashitacast [status|refresh|sets|editor]. The page is Settings > LuAshitacast; /fpui sets opens the set editor.");
            return true;
        }
        Scan(ctx);
        std::string text = installed_ ? "LuAshitacast " + fileVersion_ + " is installed." : "LuAshitacast isn't installed.";
        if (answer_ == Answer::Answered && report_)
            text += report_->profileLoaded ? " Profile: " + (report_->profileName.empty() ? std::string("(no OnLoad, name unknown)") : report_->profileName)
                                           : " No profile loaded.";
        else if (answer_ == Answer::Silent)
            text += " It didn't answer: is it loaded?";
        ctx.Print(text);
        return true;
    }

    void LuAshitacastModule::RenderStatus(Context& ctx, cfg::Grid& g)
    {
        g.Section("LuAshitacast");
        const std::string addon = installed_ ? "Installed (" + (fileVersion_.empty() ? std::string("version unknown") : "version " + fileVersion_) +
                                                   "). FarplaneUI sends its /lac commands; it doesn't bundle or change it."
                                             : "Not found in addons\\luashitacast\\. It ships with Ashita.";
        g.Info("Addon", addon.c_str());
        const char* status = "Not asked yet.";
        if (answer_ == Answer::Waiting)
            status = "Asking LuAshitacast...";
        else if (answer_ == Answer::Answered)
            status = "Loaded and answering.";
        else if (answer_ == Answer::Silent)
            status = "Not answering. Load it below, or check /addon list.";
        g.Info("Status", status);
        if (!note_.empty())
            g.Info(noteIsError_ ? "Problem" : "Last message", note_.c_str());
        if (installed_)
        {
            const bool loaded = answer_ == Answer::Answered;
            if (g.Button("Addon", loaded ? "Unloads LuAshitacast (/addon unload luashitacast). Your gear stays as it is."
                                         : "Loads LuAshitacast (/addon load luashitacast). It loads the profile for your job by itself.",
                         loaded ? "Unload addon" : "Load addon"))
            {
                if (loaded)
                {
                    ctx.core->GetChatManager()->QueueCommand(-1, "/addon unload luashitacast");
                    report_.reset();
                    answer_ = Answer::Silent;
                }
                else
                    Send(ctx, "/addon load luashitacast");
            }
        }
        if (g.Button("Check again", "Looks for the addon and your profiles again and asks LuAshitacast for its state.", "Refresh"))
        {
            Scan(ctx);
            Ask(ctx);
        }
    }

    void LuAshitacastModule::RenderProfile(Context& ctx, cfg::Grid& g)
    {
        g.Section("Profile");
        const lac::Report& r = *report_;
        std::string loaded = "None.";
        if (r.profileLoaded)
            loaded = !r.profileName.empty() ? r.profileName + " (" + std::to_string(r.sets) + " sets)"
                                            : "Yes, without OnLoad, so LuAshitacast doesn't record its file (" + std::to_string(r.sets) + " sets)";
        g.Info("Loaded", loaded.c_str());

        if (profiles_.empty())
            g.Info("Files", characterFolder_.empty() ? "Log in to see your profiles." : "No profiles yet. Create makes one for this job.");
        else
        {
            std::vector<std::string> labels;
            labels.reserve(profiles_.size());
            for (const auto& p : profiles_)
                labels.push_back(p.file + (p.autoLoad ? "  (this job)" : "") + (p.characterFolder ? "" : "  (shared)"));
            std::vector<const char*> items;
            for (const auto& l : labels)
                items.push_back(l.c_str());
            pick_ = std::clamp(pick_, 0, static_cast<int>(items.size()) - 1);
            g.Choice("Profile file", "Your character's folder first, then the shared folder above it. (this job): the file "
                                     "LuAshitacast loads by itself.", pick_, items.data(), static_cast<int>(items.size()));
            const lac::Profile& p = profiles_[static_cast<size_t>(pick_)];
            if (g.Button("Load", p.shadowed ? "Your character's folder has a file with this name, and /lac load finds that one first."
                                            : "Loads this file (/lac load).", "Load"))
            {
                if (p.shadowed)
                    SetNote("/lac load would load " + p.file + " from your character's folder instead.", true);
                else
                    Send(ctx, lac::LoadCommand(p.file));
            }
        }
        if (r.profileLoaded)
        {
            if (g.Button("Reload", "Reads the loaded profile from disk again (/lac reload).", "Reload"))
                Send(ctx, "/lac reload");
            if (g.Button("Unload", "Unloads the profile (/lac unload). LuAshitacast stays loaded.", "Unload profile"))
                Send(ctx, "/lac unload");
        }
        if (!r.profilePath.empty() && g.Button("Edit", "Opens the loaded profile in VS Code, Notepad++ or Notepad. Reload after saving.", "Open file"))
            mod::OpenTextFile(r.profilePath, 1);
        if (FolderExists(characterFolder_) && g.Button("Sets", "Opens the set editor window (/fpui sets): your profiles' sets as the equipment grid, "
                                                               "with an item picker, priority lists and checks. Nothing is written until you Save.",
                                                       "Edit sets"))
            OpenSetsWindow(ctx);
        const std::string& folder = FolderExists(characterFolder_) ? characterFolder_ : profileRoot_;
        if (FolderExists(folder) && g.Button("Folder", "Opens your profile folder in Explorer.", "Open folder"))
            OpenFolder(folder);
    }

    void LuAshitacastModule::RenderSlots(Context& ctx, cfg::Grid& g)
    {
        g.Section("Slots");
        for (size_t i = 0; i < lac::kSlotCount; ++i)
        {
            bool locked = report_->locked[i];
            if (g.Toggle(lac::kSlots[i], "On: LuAshitacast leaves this slot alone (/lac disable).", locked))
            {
                report_->locked[i] = locked; // shown at once; the report after the command confirms it
                Send(ctx, lac::SlotCommand(i, locked));
            }
        }
        if (g.Button("All slots", "Locks every slot (/lac disable all).", "Lock all"))
            Send(ctx, "/lac disable all");
        if (g.Button("No slots", "Unlocks every slot (/lac enable all).", "Unlock all"))
            Send(ctx, "/lac enable all");
        const bool armed = nakedArmedAt_ >= 0 && Now() - nakedArmedAt_ < kNakedConfirm;
        if (g.Button("Naked", armed ? "Click again to take off all your gear and lock every slot." : "Takes off all your gear and locks every slot (/lac naked).",
                     armed ? "Click to confirm" : "Naked"))
        {
            if (armed)
            {
                nakedArmedAt_ = -1;
                Send(ctx, "/lac naked");
            }
            else
                nakedArmedAt_ = Now();
        }

        g.Section("Session");
        bool debug = report_->debug;
        if (g.Toggle("Debug", "Prints every swap to the chat log (/lac debug).", debug))
            Send(ctx, lac::DebugCommand(debug));
        bool safe = report_->safeCall;
        if (g.Toggle("Safe calls", "On: an error in your profile is caught and printed. Off: a full Lua error, for debugging (/lac safecall).", safe))
            Send(ctx, "/lac safecall");
        bool addSet = report_->allowAddSet;
        if (g.Toggle("Allow /lac addset", "Lets /lac addset rewrite the 'local sets' table in your profile file. LuAshitacast turns this off "
                                          "again on every profile load.", addSet))
            Send(ctx, lac::AllowAddSetCommand(addSet));
        if (g.Button("Its settings", "Opens LuAshitacast's own settings window (/lac): bags, timing, and the rest it saves itself.", "Open /lac"))
            ctx.core->GetChatManager()->QueueCommand(-1, "/lac");
    }

    // Free-form (outside a card): a text field for the profile's HandleCommand.
    void LuAshitacastModule::RenderForward(Context& ctx, host::Gui* gui)
    {
        gui->TextUnformatted("Send to your profile (/lac fwd): what your profile's HandleCommand takes, e.g. a mode toggle.");
        gui->SetNextItemWidth(320.0f);
        const bool enter = gui->InputTextWithHint("##lac_fwd", "toggle acc", forward_, sizeof(forward_), ImGuiInputTextFlags_EnterReturnsTrue);
        gui->SameLine();
        if ((gui->Button("Send##lac_fwd") || enter) && forward_[0] != '\0')
        {
            const std::string command = lac::ForwardCommand(forward_);
            if (command.empty())
                SetNote("That can't be sent: one line of text, up to 200 characters.", true);
            else
            {
                Send(ctx, command);
                forward_[0] = '\0';
            }
        }
    }

    void LuAshitacastModule::RenderSettings(Context& ctx, host::Gui* gui)
    {
        if (!pageOpen_)
        {
            pageOpen_ = true;
            Scan(ctx);
            Ask(ctx);
        }
        if (ctx.settingsSection == kSetsSection) // the sets are edited in their own window: one editor, one look
        {
            cfg::Grid g(gui, ctx);
            g.Section("Sets");
            g.Info("Set editor", "Your profiles' sets are edited in the set editor window: the sets on the left, the equipment grid "
                                 "in the middle, every piece of gear on the right. Nothing is written until you Save.");
            if (g.Button("Open", "Opens the set editor window (/fpui sets).", "Open the set editor"))
                OpenSetsWindow(ctx);
            g.Free();
            return;
        }
        cfg::Grid g(gui, ctx);
        RenderStatus(ctx, g);
        if (answer_ == Answer::Answered && report_)
        {
            RenderProfile(ctx, g);
            RenderNewProfile(ctx, g);
            RenderSaveSet(ctx, g);
            RenderBackups(ctx, g);
            RenderRag(ctx, g);
            RenderSlots(ctx, g);
            g.Free();
            RenderForward(ctx, gui);
        }
        else
            g.Free();
    }
    // ---- profiles FarplaneUI writes (lacfiles.hpp) -----------------------------------------------------

    void LuAshitacastModule::Load(host::Config* cfg, const char* alias)
    {
        constexpr const char* S = "luashitacast";
        autoBlank_ = cfg->GetBool(alias, S, "autoBlank", autoBlank_);
        skipJobs_.clear();
        std::istringstream in(ui::GetS(cfg, alias, S, "skip", ""));
        for (std::string item; std::getline(in, item, ',');)
            if (!item.empty())
                skipJobs_.insert(item);
    }

    void LuAshitacastModule::Save(host::Config* cfg, const char* alias) const
    {
        constexpr const char* S = "luashitacast";
        ui::SetB(cfg, alias, S, "autoBlank", autoBlank_);
        std::string skip;
        for (const auto& item : skipJobs_)
            skip += (skip.empty() ? "" : ",") + item;
        cfg->SetValue(alias, S, "skip", skip.c_str());
    }

    auto LuAshitacastModule::JobFile(void) const -> std::string
    {
        return characterFolder_.empty() || job_.empty() ? std::string() : characterFolder_ + job_ + ".lua";
    }

    // LuAshitacast found no profile for this character and job (on login or a job change): tell the player once per
    // job and session, or create one when they asked for that: Rag's profile for the job when FarplaneUI ships one,
    // else LuAshitacast's blank. Never writes over a file.
    void LuAshitacastModule::NoProfile(Context& ctx, const std::string& asked)
    {
        Scan(ctx);
        if (job_.empty() || asked != player_ + "_" + job_ || noticedJob_ == job_)
            return;
        noticedJob_ = job_;
        if (skipJobs_.count(playerFolder_ + ":" + job_) != 0 || FileExists(JobFile()))
            return;
        if (autoBlank_ && !RagTemplate(ctx).empty())
        {
            // CreateRag writes the job file only where none exists (no gate) and loads it; its note says what it did.
            if (CreateRag(ctx, false))
                ctx.Print("LuAshitacast had no " + job_ + " profile: wrote Rag's " + job_ + ".lua and loaded it. Settings > LuAshitacast "
                          "lists what to set before it's right for you (Before it loads).");
            else
                ctx.Print("LuAshitacast had no " + job_ + " profile, and Rag's couldn't be written: see Settings > LuAshitacast.");
            return;
        }
        if (autoBlank_)
        {
            ctx.Print("LuAshitacast had no " + job_ + " profile, and Rag's has none for this job: created a blank " + job_ +
                      ".lua (/lac newlua).");
            Send(ctx, "/lac newlua");
            return;
        }
        ctx.Print("LuAshitacast has no " + job_ + " profile for you yet. Settings > LuAshitacast > New profile can create one.");
    }

    // Writes FarplaneUI's starter for the job. Replacing needs gate_ open (backed up and confirmed).
    auto LuAshitacastModule::CreateStarter(Context& ctx, bool replacing) -> bool
    {
        const std::string target = JobFile();
        std::string templateText;
        {
            std::ifstream f(ctx.resourceDir + "luashitacast\\starter.lua", std::ios::binary);
            templateText.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        const std::string text = lacfiles::StarterProfile(templateText, job_);
        if (target.empty() || text.empty())
        {
            SetNote("FarplaneUI's starter is missing: copy assets\\luashitacast\\ to " + ctx.resourceDir + "luashitacast\\.", true);
            return false;
        }
        const lacfiles::Result r = lacfiles::WriteProfile(target, text, replacing ? &gate_ : nullptr);
        gate_.Reset();
        if (!r.ok)
        {
            SetNote(r.error, true);
            return false;
        }
        const bool wasLoaded = report_ && !report_->profilePath.empty() && _stricmp(report_->profilePath.c_str(), target.c_str()) == 0;
        Send(ctx, wasLoaded ? "/lac reload" : lac::LoadCommand(job_ + ".lua"));
        SetNote("Wrote FarplaneUI's starter to " + target + ".", false);
        Scan(ctx);
        return true;
    }

    auto LuAshitacastModule::RagTemplate(const Context& ctx) const -> std::string
    {
        if (job_.empty())
            return {};
        const std::string path = ctx.resourceDir + "luashitacast\\rag\\" + job_ + ".lua";
        return FileExists(path) ? path : std::string();
    }

    // Writes Rag's common\ files into the character folder (with the instructions flag set, never over a file you
    // edited), then the job profile unchanged, and loads it.
    auto LuAshitacastModule::CreateRag(Context& ctx, bool replacing) -> bool
    {
        const std::string target = JobFile();
        const std::string source = RagTemplate(ctx);
        std::string profileText;
        {
            std::ifstream f(source, std::ios::binary);
            if (f)
                profileText.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        if (target.empty() || source.empty() || !lacfiles::IsRagProfile(profileText))
        {
            gate_.Reset();
            SetNote("Rag's has no " + job_ + " profile (FarplaneUI ships 18 in " + ctx.resourceDir + "luashitacast\\rag\\).", true);
            return false;
        }
        const auto plan = lacfiles::PlanCommon(ctx.resourceDir + "luashitacast\\rag\\common", characterFolder_, profileRoot_);
        if (plan.empty())
        {
            gate_.Reset();
            SetNote("Rag's common\\ files are missing from " + ctx.resourceDir + "luashitacast\\rag\\; nothing was written.", true);
            return false;
        }
        // The helpers first: a profile written without them would fail to load.
        const lacfiles::Result common = lacfiles::InstallCommon(plan, characterFolder_);
        if (!common.ok)
        {
            gate_.Reset();
            SetNote(common.error, true);
            return false;
        }
        const lacfiles::Result r = lacfiles::WriteProfile(target, profileText, replacing ? &gate_ : nullptr);
        gate_.Reset();
        if (!r.ok)
        {
            SetNote(r.error, true);
            return false;
        }
        const bool wasLoaded = report_ && !report_->profilePath.empty() && _stricmp(report_->profilePath.c_str(), target.c_str()) == 0;
        Send(ctx, wasLoaded ? "/lac reload" : lac::LoadCommand(job_ + ".lua"));
        std::string kept, root;
        for (const auto& f : plan)
        {
            if (f.action == lacfiles::CommonAction::Kept)
                kept += (kept.empty() ? "" : ", ") + f.name;
            if (f.action == lacfiles::CommonAction::AtRoot)
                root += (root.empty() ? "" : ", ") + f.name;
        }
        std::string note = "Wrote Rag's " + job_ + " profile to " + target + ", with its common\\ files. See Before it loads, below.";
        if (!kept.empty())
            note += " Kept your own common\\" + kept + " (edited, so not replaced).";
        if (!root.empty())
            note += " Using the common\\" + root + " you have in " + profileRoot_ + "common\\.";
        SetNote(note, !kept.empty());
        Scan(ctx);
        return true;
    }

    void LuAshitacastModule::RenderNewProfile(Context& ctx, cfg::Grid& g)
    {
        if (job_.empty())
            return;
        g.Section("New profile");
        const std::string target = JobFile();
        const std::string jobFile = job_ + ".lua";
        if (gate_.Warned() || gate_.BackedUp())
        {
            RenderReplace(ctx, g, target);
            return;
        }
        if (!FileExists(target))
        {
            const auto shared = std::find_if(profiles_.begin(), profiles_.end(), [](const lac::Profile& p) { return p.autoLoad && !p.characterFolder; });
            if (shared != profiles_.end())
                g.Info("Note", (shared->file + " in the shared folder loads for " + job_ + " now. A new " + jobFile +
                                " in your folder would load instead; the shared file isn't touched.").c_str());
            if (g.Button("Starter", ("Writes FarplaneUI's starter as " + jobFile + ": Idle, TP and Resting sets by status, and Precast, "
                                     "Midcast, WS, Ability and Ranged sets, each saved with the buttons below. Then loads it.").c_str(),
                         "Create from starter"))
                CreateStarter(ctx, false);
            if (!RagTemplate(ctx).empty())
            {
                if (g.Button("Rag's", ("Writes Rag's " + job_ + " profile (github.com/yzyii/luashitacast, MIT; made for HorizonXI, 75 era) as " +
                                       jobFile + ", with the common\\ files it loads in your folder. Its gear is the author's; change it to "
                                       "yours. Then loads it.").c_str(),
                             ("Use Rag's profile for " + job_).c_str()))
                    CreateRag(ctx, false);
            }
            else
                g.Info("Rag's", ("Rag's has no " + job_ + " profile.").c_str());
            if (g.Button("Blank", ("LuAshitacast's own empty profile (/lac newlua), " + jobFile + ". It never overwrites a file.").c_str(),
                         "Create blank"))
                Send(ctx, "/lac newlua");
            const std::string key = playerFolder_ + ":" + job_;
            bool skip = skipJobs_.count(key) != 0;
            if (g.Toggle(("Don't offer for " + job_).c_str(), "No chat message when LuAshitacast finds no profile for this job.", skip))
            {
                if (skip)
                    skipJobs_.insert(key);
                else
                    skipJobs_.erase(key);
                ctx.MarkDirty();
            }
        }
        else
        {
            const std::string changed = Changed(target);
            g.Info("This job", (jobFile + " in your folder" + (changed.empty() ? "" : ", " + changed) + ".").c_str());
            if (g.Button("Starter", ("Replaces " + jobFile + " with FarplaneUI's starter. It backs up your whole profile folder first and "
                                     "asks again before writing.").c_str(),
                         "Replace with starter..."))
            {
                replaceWith_ = Source::Starter;
                gate_.Warn(target);
            }
            if (!RagTemplate(ctx).empty())
            {
                if (g.Button("Rag's", ("Replaces " + jobFile + " with Rag's " + job_ + " profile and adds the common\\ files it loads. "
                                       "It backs up your whole profile folder first and asks again before writing.").c_str(),
                             ("Use Rag's profile for " + job_ + "...").c_str()))
                {
                    replaceWith_ = Source::Rag;
                    gate_.Warn(target);
                }
            }
            else
                g.Info("Rag's", ("Rag's has no " + job_ + " profile.").c_str());
        }
        if (g.Toggle("Create when missing", "When LuAshitacast finds no profile for a job, create one by itself: Rag's profile for the "
                                            "job, or LuAshitacast's blank one (/lac newlua) for a job Rag's doesn't cover. It never "
                                            "replaces a file. Off: a chat message instead.",
                     autoBlank_))
            ctx.MarkDirty();
    }

    // Replacing a profile: warned -> "Back up and continue" (verified copy of the whole character folder) -> "Replace".
    void LuAshitacastModule::RenderReplace(Context& ctx, cfg::Grid& g, const std::string& target)
    {
        const std::string jobFile = job_ + ".lua";
        const lac::Report* r = report_ ? &*report_ : nullptr;
        const bool loadedThis = r != nullptr && _stricmp(r->profilePath.c_str(), target.c_str()) == 0;
        std::string what = "This replaces " + target;
        const std::string changed = Changed(target);
        what += " (your " + job_ + " profile" + (loadedThis ? ", " + std::to_string(r->sets) + " sets" : "") + (changed.empty() ? "" : ", " + changed) + ").";
        g.Info("Warning", what.c_str());
        if (gate_.Warned())
        {
            g.Info("Backup", ("Your whole folder " + characterFolder_ + " is copied to " + backupRoot_ + "<date_time>\\ first.").c_str());
            if (g.Button("Step 1", "Copies the folder, checks every copy, then asks you to confirm.", "Back up and continue"))
            {
                const auto b = lacfiles::BackupFolder(characterFolder_, backupRoot_, LocalStamp(),
                                                      (replaceWith_ == Source::Rag ? "before Rag's profile for " : "before FarplaneUI starter for ") + job_);
                gate_.Backed(target, b);
                if (!b.ok)
                    SetNote("Backup failed, nothing was replaced: " + b.error, true);
                else if (!gate_.BackedUp())
                    SetNote("The backup doesn't hold " + jobFile + ", so nothing was replaced.", true);
                backups_ = lacfiles::ListBackups(backupRoot_);
            }
        }
        else if (gate_.BackedUp())
        {
            g.Info("Backed up to", gate_.Backup().string().c_str());
            if (g.Button("Backup", "Opens the backup in Explorer.", "Open backup folder"))
                OpenFolder(gate_.Backup().string());
            const bool rag = replaceWith_ == Source::Rag;
            if (g.Button("Step 2", ((rag ? "Writes Rag's profile over " : "Writes FarplaneUI's starter over ") + jobFile +
                                    ". The backup can put it back (Backups, below).").c_str(),
                         ("Replace " + jobFile + (rag ? " with Rag's" : " with the starter")).c_str()))
            {
                if (gate_.Confirm(target))
                    rag ? CreateRag(ctx, true) : CreateStarter(ctx, true);
            }
        }
        if (g.Button("Cancel", "Leaves your profile as it is.", "Cancel"))
            gate_.Reset();
    }

    void LuAshitacastModule::RenderSaveSet(Context& ctx, cfg::Grid& g)
    {
        if (!report_->profileLoaded)
            return;
        g.Section("Save what I'm wearing");
        if (!report_->allowAddSet)
        {
            g.Info("Off", "This profile doesn't allow /lac addset. Turn on 'Allow /lac addset' under Session (it rewrites the profile's "
                          "'local sets' table, with a backup in its backups folder).");
            return;
        }
        constexpr int kSets = static_cast<int>(std::size(kStarterSets));
        savePick_ = std::clamp(savePick_, 0, kSets - 1);
        g.Choice("Set", "Idle, TP and Resting are equipped by status in FarplaneUI's starter; Precast, Midcast, WS, Ability and Ranged "
                        "on those actions.", savePick_, kStarterSets, kSets);
        const std::string label = std::string("Save as ") + kStarterSets[savePick_];
        if (g.Button("Save", "Writes what you're wearing into the loaded profile under that name (/lac addset). LuAshitacast keeps a copy of "
                             "the file in its backups folder and reloads the profile.", label.c_str()))
            Send(ctx, lac::AddSetCommand(kStarterSets[savePick_]));
    }

    void LuAshitacastModule::Restore(Context& ctx, bool all)
    {
        if (backups_.empty())
            return;
        const lacfiles::BackupInfo& b = backups_[static_cast<size_t>(backupPick_)];
        // The current folder is backed up first, so a restore can be undone the same way.
        if (FolderExists(characterFolder_))
        {
            const auto before = lacfiles::BackupFolder(characterFolder_, backupRoot_, LocalStamp(), "before restoring " + b.name);
            if (!before.ok)
            {
                SetNote("Couldn't back up your folder first, so nothing was restored: " + before.error, true);
                return;
            }
        }
        const std::vector<std::string> files = all ? std::vector<std::string>() : std::vector<std::string>{job_ + ".lua"};
        const lacfiles::Result r = lacfiles::RestoreFiles(b, files, characterFolder_);
        if (!r.ok)
        {
            SetNote("Restore failed: " + r.error, true);
            return;
        }
        SetNote("Restored " + std::string(all ? "your folder" : job_ + ".lua") + " from " + b.name + ".", false);
        if (report_ && report_->profileLoaded)
            Send(ctx, "/lac reload");
        Scan(ctx);
    }

    void LuAshitacastModule::RenderBackups(Context& ctx, cfg::Grid& g)
    {
        if (backupRoot_.empty())
            return;
        g.Section("Backups");
        if (FolderExists(characterFolder_) && g.Button("Back up now", ("Copies " + characterFolder_ + " to " + backupRoot_ + ".").c_str(), "Back up now"))
        {
            const auto b = lacfiles::BackupFolder(characterFolder_, backupRoot_, LocalStamp(), "by hand");
            SetNote(b.ok ? "Backed up to " + b.folder.string() + "." : "Backup failed: " + b.error, !b.ok);
            backups_ = lacfiles::ListBackups(backupRoot_);
        }
        if (backups_.empty())
        {
            g.Info("None yet", "FarplaneUI backs up your profile folder before it replaces or restores anything.");
            return;
        }
        std::vector<std::string> labels;
        for (const auto& b : backups_)
            labels.push_back(b.name + "  " + b.reason + " (" + std::to_string(b.files.size()) + " files)");
        std::vector<const char*> items;
        for (const auto& l : labels)
            items.push_back(l.c_str());
        backupPick_ = std::clamp(backupPick_, 0, static_cast<int>(items.size()) - 1);
        g.Choice("Backup", "Newest first. Each is a plain copy of your profile folder, with backup.txt saying why it was made.", backupPick_,
                 items.data(), static_cast<int>(items.size()));
        const lacfiles::BackupInfo& b = backups_[static_cast<size_t>(backupPick_)];
        const bool armed = restoreArmedAt_ >= 0 && Now() - restoreArmedAt_ < kRestoreConfirm;
        const std::string jobFile = job_ + ".lua";
        const bool hasJob = !job_.empty() && std::find(b.files.begin(), b.files.end(), jobFile) != b.files.end();
        if (hasJob)
        {
            const bool mine = armed && restoreArmedAll_ == 2;
            if (g.Button("Restore file", ("Puts " + jobFile + " back from this backup. Your folder is backed up first.").c_str(),
                         mine ? "Click to confirm" : ("Restore " + jobFile).c_str()))
            {
                if (mine)
                {
                    restoreArmedAt_ = -1;
                    Restore(ctx, false);
                }
                else
                {
                    restoreArmedAt_  = Now();
                    restoreArmedAll_ = 2;
                }
            }
        }
        const bool allArmed = armed && restoreArmedAll_ == 1;
        if (g.Button("Restore all", "Puts every file of this backup back into your profile folder. Your folder is backed up first; files "
                                    "added since stay.",
                     allArmed ? "Click to confirm" : "Restore all"))
        {
            if (allArmed)
            {
                restoreArmedAt_ = -1;
                Restore(ctx, true);
            }
            else
            {
                restoreArmedAt_  = Now();
                restoreArmedAll_ = 1;
            }
        }
        if (FolderExists(backupRoot_) && g.Button("Folder", "Opens the backups in Explorer, to restore by hand.", "Open backups folder"))
            OpenFolder(backupRoot_);
    }

    // Rag's profiles ask for a few edits before they behave (their docs\New-User.md). Shown while your job's profile
    // is one of Rag's: each item with the file to open. The reminder flags FarplaneUI sets itself when it installs.
    void LuAshitacastModule::RenderRag(Context& ctx, cfg::Grid& g)
    {
        const std::string target = JobFile();
        if (target.empty() || !FileExists(target))
            return;
        std::string text;
        {
            std::ifstream f(target, std::ios::binary);
            if (!f)
                return;
            text.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        if (!lacfiles::IsRagProfile(text))
            return;
        const std::string jobFile = job_ + ".lua";
        // The copy LuAshitacast loads: the character folder's, else the one in the luashitacast folder.
        auto common = [&](const std::string& name) {
            const std::string mine = characterFolder_ + "common\\" + name;
            return FileExists(mine) ? mine : profileRoot_ + "common\\" + name;
        };
        const auto loads = lacfiles::CommonLoads(text);
        const bool mage  = std::find(loads.begin(), loads.end(), "gcmage.lua") != loads.end();
        g.Section("Before it loads");
        g.Info("Rag's profile", (jobFile + " is Rag's (made for HorizonXI). Work through these once; docs are in " + ctx.resourceDir +
                                 "luashitacast\\rag\\docs\\.").c_str());
        int n = 0;
        auto open = [&](const std::string& path, const std::string& tip) {
            const size_t slash = path.find_last_of("\\/");
            // "##ragN": the same file can be offered twice, and each button needs its own ImGui id.
            const std::string button = "Open " + (slash == std::string::npos ? path : path.substr(slash + 1)) + "##rag" + std::to_string(n++);
            if (FileExists(path) && g.Button("File", tip.c_str(), button.c_str()))
                mod::OpenTextFile(path, 1);
        };
        // The reminder flags: set on install; shown so a copy kept from before (yours, or at the root) is visible.
        for (const char* name : {"gcinclude-rag.lua", mage ? "gcmage.lua" : "gcmelee.lua"})
        {
            const std::string path = common(name);
            std::string body;
            std::ifstream f(path, std::ios::binary);
            if (f)
                body.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
            const int state = lacfiles::InstructionsRead(body);
            if (state == 1)
                continue;
            g.Info(name, state == 0 ? "i_can_read_and_follow_instructions_test is false: the profile prints reminders until it is true."
                                    : "Not found: use Rag's profile again to install common\\.");
            open(path, "Set i_can_read_and_follow_instructions_test = true near the top, save, then Reload.");
        }
        g.Info(mage ? "Fast Cast, MP" : "Fast Cast, HP",
               mage ? "Set fastCastValue (your gear's Fast Cast) and the MaxMP values for your subjobs at the top of the profile."
                    : "Set fastCastValue and the MaxHP value at the top of the profile, if your job casts.");
        open(target, "The settings are the first lines of the file.");
        if (mage)
        {
            const bool flow = ctx.core != nullptr && ctx.core->GetPluginManager()->IsLoaded("packetflow");
            g.Info("PacketFlow", flow ? "PacketFlow is loaded: the midcast delays fit."
                                      : "The midcast delay assumes the PacketFlow plugin. Without it, set the delay as gcmage.lua's first lines say.");
            if (!flow)
                open(common("gcmage.lua"), "The delay is near the top of the file.");
        }
        g.Info("Horizon gear", "Some sets name gear only HorizonXI has. Comment out what this server doesn't have, or LuAshitacast skips it.");
        open(target, "Each gear piece is a line in the sets near the top.");
    }

    // ---- Profile writes for the set editor window (lacsetswin.cpp) -------------------------------------------

    namespace
    {
        auto ReadText(const std::string& path, std::string& out) -> bool
        {
            std::ifstream f(path, std::ios::binary);
            if (!f)
                return false;
            out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
            return !f.bad();
        }

        auto BaseName(const std::string& path) -> std::string
        {
            const size_t slash = path.find_last_of("\\/");
            return slash == std::string::npos ? path : path.substr(slash + 1);
        }

        auto SameFolder(const std::string& file, const std::string& folder) -> bool
        {
            if (file.empty() || folder.empty())
                return false;
            const auto a = std::filesystem::path(file).lexically_normal().parent_path().string();
            const auto b = std::filesystem::path(folder).lexically_normal().parent_path().string();
            return !a.empty() && _stricmp(a.c_str(), b.c_str()) == 0;
        }
    } // namespace

    auto LuAshitacastModule::EditableFile(std::string& why) const -> std::string
    {
        const std::string file = report_ ? report_->profilePath : std::string();
        if (!report_ || !report_->profileLoaded)
            why = "No profile is loaded. Load one under General.";
        else if (file.empty())
            why = "LuAshitacast doesn't say which file it loaded (the profile has no OnLoad), so it can't be edited here. Use Open file under General.";
        else if (!SameFolder(file, characterFolder_))
            why = BaseName(file) + " isn't in your character folder (" + characterFolder_ + "), which is what FarplaneUI backs up, so it isn't "
                  "edited here. Use Open file under General.";
        else if (!FileExists(file))
            why = file + " isn't there any more.";
        else
            return file;
        return {};
    }

    // Writes a changed profile: it has to load (Lua syntax), the character folder is backed up (once while the set
    // editor or the settings window stays open; later writes reuse that verified backup through the ReplaceGate, so
    // nothing is replaced without one), the file on disk must still be what this change started from, then
    // /lac reload.
    auto LuAshitacastModule::WriteProfileText(Context& ctx, const std::string& file, const std::string& before, const std::string& after,
                                              std::string& why) -> bool
    {
        const std::string base  = BaseName(file);
        const std::string error = luasrc::CheckLuaSyntax(after, base);
        if (!error.empty())
        {
            why = "Not saved, the file wouldn't load: " + error;
            return false;
        }
        std::string now;
        if (!ReadText(file, now) || now != before)
        {
            why = base + " changed on disk since it was read here. Nothing was written; try again.";
            return false;
        }
        if (_stricmp(editBackupFile_.c_str(), file.c_str()) != 0 || !editBackup_.ok)
        {
            editBackup_ = lacfiles::BackupFolder(characterFolder_, backupRoot_, LocalStamp(), "before FarplaneUI set edits to " + base);
            backups_    = lacfiles::ListBackups(backupRoot_);
            if (!editBackup_.ok)
            {
                why            = "Not saved: the backup of your folder failed: " + editBackup_.error;
                editBackupFile_.clear();
                return false;
            }
            editBackupFile_ = file;
        }
        editGate_.Warn(file);
        editGate_.Backed(file, editBackup_);
        if (!editGate_.Confirm(file))
        {
            editGate_.Reset();
            why = "Not saved: the backup doesn't hold " + base + ".";
            return false;
        }
        const lacfiles::Result r = lacfiles::WriteProfile(file, after, &editGate_);
        editGate_.Reset();
        if (!r.ok)
        {
            why = r.error;
            return false;
        }
        Send(ctx, "/lac reload");
        return true;
    }
} // namespace farplaneui
