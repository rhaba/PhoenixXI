/**
 * Farplane UI - LuAshitacast profile files: backups, restores and the starter profile (no Ashita here, so it is
 * tested headless against a temporary folder).
 *
 * The rules the settings page relies on:
 *   - WriteProfile never replaces a file unless the caller passes a ReplaceGate that was opened by a verified backup of
 *     that file's folder and then confirmed (two clicks).
 *   - A backup is a plain, verified copy of a character folder, outside LuAshitacast's folders:
 *     <backup root>\<yyyy-mm-dd_hhmmss>\ with a backup.txt manifest. A failed copy leaves no backup behind.
 *   - A restore only writes files the manifest lists, inside the target folder.
 */

#ifndef FARPLANEUI_LACFILES_HPP_INCLUDED
#define FARPLANEUI_LACFILES_HPP_INCLUDED

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace farplaneui::lacfiles
{
    namespace fs = std::filesystem;

    inline constexpr const char* kManifest = "backup.txt";

    // Local time, passed in so tests don't read the clock.
    struct Stamp
    {
        int year{0}, month{0}, day{0}, hour{0}, minute{0}, second{0};
    };
    // "2026-12-21_173300"
    auto StampName(const Stamp& s) -> std::string;

    struct BackupResult
    {
        bool ok{false};
        fs::path folder;                // the new backup (empty when !ok)
        std::vector<std::string> files; // relative paths, '/'-separated
        std::string error;              // what failed and where
    };
    // Copies every file under `source` (recursively) to backupRoot\<StampName(stamp)>\ (with "-2", "-3" ... when that
    // name is taken), compares each copy with its source byte for byte, and writes the manifest. On any failure the
    // partial backup is removed and `error` names the file.
    auto BackupFolder(const fs::path& source, const fs::path& backupRoot, const Stamp& stamp, std::string_view reason) -> BackupResult;

    struct BackupInfo
    {
        fs::path folder;
        std::string name;   // the folder name (the stamp)
        std::string source, reason, time;
        std::vector<std::string> files;
    };
    // Backups under backupRoot with a readable manifest, newest first.
    auto ListBackups(const fs::path& backupRoot) -> std::vector<BackupInfo>;
    auto ReadManifest(const fs::path& backupFolder) -> BackupInfo;

    struct Result
    {
        bool ok{false};
        std::string error;
    };

    // Opens only in order: Warn(target) -> Backed(target, backup) -> Confirm(target). Anything else closes it.
    class ReplaceGate
    {
    public:
        void Warn(const fs::path& target);
        // The backup of the target's folder succeeded (a failed one closes the gate).
        void Backed(const fs::path& target, const BackupResult& backup);
        // The second click. True when the gate is now open for `target`.
        auto Confirm(const fs::path& target) -> bool;
        void Reset(void);
        auto OpenFor(const fs::path& target) const -> bool;
        auto Warned(void) const -> bool { return step_ == Step::Warned; }
        auto BackedUp(void) const -> bool { return step_ == Step::BackedUp; }
        auto Target(void) const -> const fs::path& { return target_; }
        auto Backup(void) const -> const fs::path& { return backup_; }

    private:
        enum class Step
        {
            Idle,
            Warned,
            BackedUp,
            Open,
        };
        Step step_{Step::Idle};
        fs::path target_, backup_;
    };

    // Writes `text` to `target` through a temporary file in the same folder and one rename. A file that exists is
    // replaced only when `gate` is open for it (and the gate closes after the write).
    auto WriteProfile(const fs::path& target, std::string_view text, ReplaceGate* gate) -> Result;

    // Puts `files` (empty: every file in the manifest) from the backup back into `targetFolder`. Names not in the
    // manifest, absolute names and names with ".." are refused. The caller backs up the current state first.
    auto RestoreFiles(const BackupInfo& backup, const std::vector<std::string>& files, const fs::path& targetFolder) -> Result;

    // FarplaneUI's starter profile for a job: the template text with %JOB% replaced. Empty when the template doesn't
    // have the `local sets = {` table /lac addset writes into.
    auto StarterProfile(std::string_view templateText, std::string_view job) -> std::string;

    // Rag's profiles (assets\luashitacast\rag\, github.com/yzyii/luashitacast, MIT). A job profile loads its helpers
    // with gFunc.LoadFile('common\\gcmelee.lua'), which LuAshitacast looks for in the character folder first and then
    // in config\addons\luashitacast\. The helpers have a `local i_can_read_and_follow_instructions_test = false`
    // that prints reminders until the player sets it; FarplaneUI sets it in the copies it writes.
    inline constexpr std::string_view kInstructionsFlag = "i_can_read_and_follow_instructions_test";

    // 1 when the text declares the flag true, 0 when false, -1 when it doesn't declare it.
    auto InstructionsRead(std::string_view text) -> int;
    // The text with the flag's declaration set to true (unchanged when there is none, or it is true already).
    auto SetInstructionsRead(std::string_view text) -> std::string;
    // The common\ files a profile loads directly ("gcmelee.lua", "rangedtypes.lua"), in order, once each. A Rag's
    // job profile loads gcmage.lua or gcmelee.lua.
    auto CommonLoads(std::string_view text) -> std::vector<std::string>;
    auto IsRagProfile(std::string_view text) -> bool;

    enum class CommonAction
    {
        Write,  // not in the character folder (or there unchanged from upstream): written, flag set
        Same,   // the character folder has it already, as FarplaneUI would write it
        Kept,   // the character folder has an edited copy: left alone
        AtRoot, // config\addons\luashitacast\common\ has it: a copy in the character folder would hide that one
    };
    struct CommonFile
    {
        std::string name; // "gcmage.lua"
        CommonAction action{CommonAction::Write};
        std::string text;     // what Write writes
        std::string upstream; // the bundled file as shipped: the only content Write may replace
    };
    // What installing the bundled common\ files (bundledCommon\*.lua) into characterFolder\common\ does, file by file.
    // `lacRoot` is config\addons\luashitacast\. Empty when the bundle can't be read.
    auto PlanCommon(const fs::path& bundledCommon, const fs::path& characterFolder, const fs::path& lacRoot) -> std::vector<CommonFile>;
    // Writes the plan's Write files (each through a temporary file and one rename). A file there is replaced only
    // while it is still exactly the upstream copy. Stops at the first failure.
    auto InstallCommon(const std::vector<CommonFile>& plan, const fs::path& characterFolder) -> Result;
} // namespace farplaneui::lacfiles

#endif // FARPLANEUI_LACFILES_HPP_INCLUDED
