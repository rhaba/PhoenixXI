// Headless checks for src/lacfiles.cpp against a scratch folder under %TEMP%: a backup is a verified copy, a profile is
// never replaced without a backup and a second confirmation, and a restore only writes what the backup lists.
#include "lacfiles.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

namespace lf = farplaneui::lacfiles;
namespace fs = std::filesystem;

static int failures = 0;

static void Check(bool ok, const char* expected)
{
    if (!ok)
    {
        std::fprintf(stderr, "FAIL: expected %s\n", expected);
        ++failures;
    }
}

static void Write(const fs::path& p, const std::string& text)
{
    fs::create_directories(p.parent_path());
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
}

static auto Read(const fs::path& p) -> std::string
{
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static const lf::Stamp kStamp{2026, 12, 21, 17, 33, 0};

static void Stamps(void)
{
    Check(lf::StampName(kStamp) == "2026-12-21_173300", "stamp 2026-12-21_173300");
    Check(lf::StampName({2027, 1, 2, 3, 4, 5}) == "2027-01-02_030405", "zero-padded stamp 2027-01-02_030405");
}

static void Backup(const fs::path& root)
{
    const fs::path character = root / "config" / "addons" / "luashitacast" / "Me_1";
    const fs::path backups   = root / "config" / "farplaneui" / "luashitacast-backups" / "Me_1";
    Write(character / "WAR.lua", "return { Sets = {} };");
    Write(character / "backups" / "2026.12.01_WAR.lua", "old");

    const auto b = lf::BackupFolder(character, backups, kStamp, "before FarplaneUI starter for WAR");
    Check(b.ok, "the backup to succeed");
    Check(b.folder == backups / "2026-12-21_173300", "the backup in <root>\\2026-12-21_173300");
    Check(b.files.size() == 2, "both files backed up, LuAshitacast's own backups\\ included");
    Check(Read(b.folder / "WAR.lua") == "return { Sets = {} };", "the copy to match WAR.lua");

    const auto again = lf::BackupFolder(character, backups, kStamp, "by hand");
    Check(again.ok && again.folder.filename() == "2026-12-21_173300-2", "a second backup in the same second named -2");

    const auto list = lf::ListBackups(backups);
    Check(list.size() == 2 && list[0].name == "2026-12-21_173300-2", "two backups listed, newest first");
    Check(!list.empty() && list.back().reason == "before FarplaneUI starter for WAR", "the reason read back from backup.txt");

    const auto missing = lf::BackupFolder(root / "nope", backups, kStamp, "x");
    Check(!missing.ok && !missing.error.empty(), "no backup of a folder that isn't there");
}

static void Gate(const fs::path& root)
{
    const fs::path character = root / "gate" / "Me_1";
    const fs::path backups   = root / "gate-backups";
    const fs::path target    = character / "WAR.lua";
    Write(target, "mine");

    Check(lf::WriteProfile(character / "WHM.lua", "starter", nullptr).ok, "a new file written without a gate");
    Check(Read(character / "WHM.lua") == "starter", "the new file holds the starter");
    Check(!fs::exists(character / "WHM.lua.fpui-tmp"), "no temporary file left behind");

    Check(!lf::WriteProfile(target, "starter", nullptr).ok, "an existing file not replaced without a gate");
    Check(Read(target) == "mine", "the player's file untouched after a refused write");

    lf::ReplaceGate gate;
    Check(!lf::WriteProfile(target, "starter", &gate).ok, "a closed gate refusing the write");
    gate.Warn(target);
    Check(!gate.OpenFor(target), "a warning alone not opening the gate");
    Check(!gate.Confirm(target), "confirming before the backup refused");
    Check(!gate.Warned() && !gate.BackedUp(), "an early confirm closing the gate");

    gate.Warn(target);
    lf::BackupResult failed;
    gate.Backed(target, failed);
    Check(!gate.BackedUp(), "a failed backup not counting");

    gate.Warn(target);
    lf::BackupResult other = lf::BackupFolder(character, backups, kStamp, "x");
    gate.Backed(character / "THF.lua", other);
    Check(!gate.BackedUp(), "a backup for another file not counting");

    gate.Warn(target);
    const auto backup = lf::BackupFolder(character, backups, kStamp, "before starter");
    gate.Backed(target, backup);
    Check(gate.BackedUp(), "a verified backup of the folder moving the gate on");
    Check(!lf::WriteProfile(target, "starter", &gate).ok, "no write between the backup and the second click");
    Check(gate.Confirm(target) && gate.OpenFor(target), "the second click opening the gate");
    Check(lf::WriteProfile(target, "starter", &gate).ok && Read(target) == "starter", "the starter written after backup and confirm");
    Check(!gate.OpenFor(target), "the gate closed after one write");
    Check(!lf::WriteProfile(target, "again", &gate).ok && Read(target) == "starter", "a second write needing a new backup and confirm");
    Check(Read(backup.folder / "WAR.lua") == "mine", "the backup still holding the player's file");
}

static void Restore(const fs::path& root)
{
    const fs::path character = root / "restore" / "Me_1";
    const fs::path backups   = root / "restore-backups";
    Write(character / "WAR.lua", "mine");
    Write(character / "THF.lua", "thief");
    const auto b = lf::BackupFolder(character, backups, kStamp, "test");
    Write(character / "WAR.lua", "starter");
    Write(character / "THF.lua", "changed");

    const lf::BackupInfo info = lf::ReadManifest(b.folder);
    Check(lf::RestoreFiles(info, {"WAR.lua"}, character).ok, "WAR.lua restored on its own");
    Check(Read(character / "WAR.lua") == "mine" && Read(character / "THF.lua") == "changed", "only WAR.lua put back");
    Check(lf::RestoreFiles(info, {}, character).ok && Read(character / "THF.lua") == "thief", "restore all putting THF.lua back too");

    Check(!lf::RestoreFiles(info, {"..\\evil.lua"}, character).ok, "a name with .. refused");
    Check(!lf::RestoreFiles(info, {"BLM.lua"}, character).ok, "a name the backup doesn't list refused");

    // A manifest edited by hand can't send a restore outside the folder.
    Write(b.folder / lf::kManifest, "farplaneui-lac-backup 1\nfile=..\\..\\outside.lua\nfile=C:\\x.lua\nfile=WAR.lua\n");
    const lf::BackupInfo tampered = lf::ReadManifest(b.folder);
    Check(tampered.files.size() == 1 && tampered.files[0] == "WAR.lua", "unsafe manifest names dropped on reading");
    Check(lf::ReadManifest(root / "nothing").folder.empty(), "a folder without backup.txt not a backup");
}

static void Starter(void)
{
    const std::string text = Read(fs::path(FARPLANEUI_SOURCE_DIR) / "assets" / "luashitacast" / "starter.lua");
    Check(!text.empty(), "assets\\luashitacast\\starter.lua to be readable");
    const std::string war = lf::StarterProfile(text, "WAR");
    Check(!war.empty() && war.find("%JOB%") == std::string::npos && war.find("WAR profile") != std::string::npos, "%JOB% replaced with WAR");
    // /lac addset finds the first `local sets = {` and writes into it; the starter must have it, empty.
    Check(war.find("local sets = {\n};") != std::string::npos, "an empty 'local sets = {' table for /lac addset");
    Check(war.find("gSettings.AllowAddSet = true") != std::string::npos, "AllowAddSet turned on in OnLoad");
    Check(war.find("return profile;") != std::string::npos, "the profile returned");
    Check(lf::StarterProfile("return {};", "WAR").empty(), "no starter from a template without a sets table");
}

static void Rag(const fs::path& root)
{
    // The flag: only its `local` declaration at the start of a line, and only false -> true.
    const std::string flagged = "-- set i_can_read_and_follow_instructions_test below\nlocal i_can_read_and_follow_instructions_test = false\n"
                                "if (not i_can_read_and_follow_instructions_test) then print('read') end\n";
    Check(lf::InstructionsRead(flagged) == 0, "the flag read as false");
    const std::string set = lf::SetInstructionsRead(flagged);
    Check(set.find("local i_can_read_and_follow_instructions_test = true\n") != std::string::npos && lf::InstructionsRead(set) == 1,
          "the declaration set to true");
    Check(set.find("-- set i_can_read_and_follow_instructions_test below") != std::string::npos &&
              set.find("if (not i_can_read_and_follow_instructions_test) then") != std::string::npos,
          "the comment and the use left alone");
    Check(lf::SetInstructionsRead(set) == set, "setting it twice changes nothing");
    Check(lf::InstructionsRead("x = 1\n") == -1 && lf::SetInstructionsRead("x = 1\n") == "x = 1\n", "no declaration, nothing done");
    Check(lf::InstructionsRead("y = 1 local i_can_read_and_follow_instructions_test = false\n") == -1, "a declaration mid-line isn't the one");

    // What a profile loads from common\ (written 'common\\x.lua' in Lua source: two backslash characters).
    const auto loads = lf::CommonLoads("gcmelee = gFunc.LoadFile('common\\\\gcmelee.lua')\nrangedtypes = gFunc.LoadFile(\"common/rangedtypes.lua\");\n"
                                       "again = gFunc.LoadFile('common\\\\gcmelee.lua')\nother = gFunc.LoadFile('elsewhere.lua')\n"
                                       "bad = gFunc.LoadFile('common\\\\..\\\\x.lua')\n");
    Check(loads.size() == 2 && loads[0] == "gcmelee.lua" && loads[1] == "rangedtypes.lua", "common\\ loads, once each, nothing outside common\\");
    Check(lf::IsRagProfile("gcmage = gFunc.LoadFile('common\\\\gcmage.lua')") && !lf::IsRagProfile("local sets = {};"), "a Rag's profile told apart");

    // Installing common\: written with the flag, an unchanged upstream copy updated, an edited copy kept, a root copy
    // respected, an already flagged copy left as it is.
    const fs::path bundle = root / "rag_bundle", me = root / "rag_lac" / "Me_1", lacRoot = root / "rag_lac";
    Write(bundle / "gcmage.lua", flagged);
    Write(bundle / "gcmelee.lua", flagged);
    Write(bundle / "gcinclude-rag.lua", flagged);
    Write(bundle / "conquest.lua", "return {};\n");
    Write(bundle / "notes.md", "not lua\n");
    Write(me / "common" / "gcmelee.lua", flagged);                    // unchanged upstream: updated
    Write(me / "common" / "gcinclude-rag.lua", flagged + "-- mine\n"); // edited: kept
    Write(lacRoot / "common" / "conquest.lua", "return {mine=1};\n");  // at the root: not shadowed
    auto plan = lf::PlanCommon(bundle, me, lacRoot);
    Check(plan.size() == 4, "every bundled .lua planned, nothing else");
    auto find = [&](const std::string& n) { return std::find_if(plan.begin(), plan.end(), [&](const lf::CommonFile& f) { return f.name == n; }); };
    Check(find("gcmage.lua")->action == lf::CommonAction::Write && find("gcmelee.lua")->action == lf::CommonAction::Write,
          "a missing file and an unchanged upstream copy written");
    Check(find("gcinclude-rag.lua")->action == lf::CommonAction::Kept, "an edited copy kept");
    Check(find("conquest.lua")->action == lf::CommonAction::AtRoot, "a copy at the luashitacast root not shadowed");
    Check(lf::InstallCommon(plan, me).ok, "the install written");
    Check(lf::InstructionsRead(Read(me / "common" / "gcmage.lua")) == 1 && lf::InstructionsRead(Read(me / "common" / "gcmelee.lua")) == 1,
          "the written copies have the flag set");
    Check(Read(me / "common" / "gcinclude-rag.lua") == flagged + "-- mine\n" && !fs::exists(me / "common" / "conquest.lua"),
          "the kept and root files untouched");
    Check(Read(bundle / "gcmage.lua") == flagged, "the bundle itself untouched");
    plan = lf::PlanCommon(bundle, me, lacRoot);
    Check(find("gcmage.lua")->action == lf::CommonAction::Same && find("gcmelee.lua")->action == lf::CommonAction::Same, "a second run: same");
    // A file edited between the plan and the install isn't replaced.
    Write(me / "common" / "gcmage.lua", flagged);
    plan = lf::PlanCommon(bundle, me, lacRoot);
    Write(me / "common" / "gcmage.lua", flagged + "-- edited meanwhile\n");
    Check(!lf::InstallCommon(plan, me).ok && Read(me / "common" / "gcmage.lua") == flagged + "-- edited meanwhile\n", "a file changed meanwhile kept");

    // The vendored bundle: 18 job profiles that are Rag's, each loading only common\ files that are bundled.
    const fs::path dir = fs::path(FARPLANEUI_SOURCE_DIR) / "assets" / "luashitacast" / "rag";
    int jobs = 0;
    for (const auto& entry : fs::directory_iterator(dir))
    {
        if (entry.path().extension() != ".lua")
            continue;
        ++jobs;
        const std::string text = Read(entry.path());
        bool ok = lf::IsRagProfile(text);
        for (const auto& c : lf::CommonLoads(text))
            ok = ok && fs::exists(dir / "common" / c);
        if (!ok)
            std::printf("  (%s)\n", entry.path().filename().string().c_str());
        Check(ok, "a vendored Rag's profile, its common\\ files vendored");
    }
    Check(jobs == 18, "18 vendored Rag's job profiles");
    int flags = 0;
    for (const char* n : {"gcinclude-rag.lua", "gcmage.lua", "gcmelee.lua"})
        flags += lf::InstructionsRead(Read(dir / "common" / n)) == 0 ? 1 : 0;
    Check(flags == 3, "the three helpers ship with upstream's flag (false)");
}

int main()
{
    const fs::path root = fs::temp_directory_path() / "fpui_lacfiles_test";
    std::error_code ec;
    fs::remove_all(root, ec);
    Stamps();
    Backup(root);
    Gate(root);
    Restore(root);
    Starter();
    Rag(root);
    fs::remove_all(root, ec);
    if (failures != 0)
    {
        std::fprintf(stderr, "lacfiles: %d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    std::puts("lacfiles: all checks passed");
    return EXIT_SUCCESS;
}
