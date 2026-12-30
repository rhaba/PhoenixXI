// Headless checks for src/luashitacast.cpp: the probe's report, LuAshitacast's chat lines, the /lac commands the
// settings page sends, and which profile LuAshitacast would load by itself.
#include "luashitacast.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace lac = farplaneui::lac;

static int failures = 0;

static void Check(bool ok, const char* expected)
{
    if (!ok)
    {
        std::fprintf(stderr, "FAIL: expected %s\n", expected);
        ++failures;
    }
}

static void Report(void)
{
    const std::string text = "farplaneui-lac 1\nversion=2.14\nloaded=1\npath=C:\\PhoenixXI\\config\\addons\\luashitacast\\Me_1\\WAR.lua\n"
                             "name=WAR.lua\nsets=12\ndebug=1\nsafecall=0\naddset=1\nlocked=1000000000000001\n";
    const auto r = lac::ParseReport(text);
    Check(r.has_value(), "a full report to parse");
    if (!r)
        return;
    Check(r->version == "2.14", "version 2.14");
    Check(r->profileLoaded && r->profileName == "WAR.lua", "profile WAR.lua loaded");
    Check(r->profilePath.find("Me_1\\WAR.lua") != std::string::npos, "the profile's full path");
    Check(r->sets == 12, "12 sets");
    Check(r->debug && !r->safeCall && r->allowAddSet, "debug on, safecall off, addset on");
    Check(r->locked[0] && r->locked[15] && !r->locked[1], "Main and Back locked, Sub not");

    const auto crlf = lac::ParseReport("farplaneui-lac 1\r\nloaded=0\r\nfuture=anything\r\n");
    Check(crlf.has_value() && !crlf->profileLoaded, "CRLF lines and an unknown key to be accepted");
    Check(lac::ParseReport(std::string("farplaneui-lac 1\nloaded=0\n") + '\0').has_value(), "a trailing NUL to be ignored");

    Check(!lac::ParseReport("").has_value(), "an empty buffer to be refused");
    Check(!lac::ParseReport("farplaneui-lac 2\nloaded=1\n").has_value(), "another format version to be refused");
    Check(!lac::ParseReport("farplaneui-lac 1\nloaded=yes\n").has_value(), "a flag that isn't 0/1 to be refused");
    Check(!lac::ParseReport("farplaneui-lac 1\nlocked=101\n").has_value(), "a lock string that isn't 16 slots to be refused");
    Check(!lac::ParseReport("farplaneui-lac 1\nsets=-3\n").has_value(), "a negative set count to be refused");
    Check(!lac::ParseReport("farplaneui-lac 1\nsets=12x\n").has_value(), "a set count with junk to be refused");
    Check(!lac::ParseReport("farplaneui-lac 1\nno equals sign\n").has_value(), "a line without '=' to be refused");
    Check(!lac::ParseReport("farplaneui-lac 1\nname=a\tb\n").has_value(), "a control character to be refused");
    Check(!lac::ParseReport("farplaneui-lac 1\n" + std::string(lac::kMaxReportBytes, 'x')).has_value(), "an oversized buffer to be refused");
}

static void ChatLines(void)
{
    // chat.header('LuAshitacast') .. chat.message('Loaded profile: ') .. chat.color1(2, 'WAR.lua'), as Ashita's chat lib builds it.
    const std::string loaded = "\x1E\x51[\x1E\x06LuAshitacast\x1E\x51]\x1E\x01 \x1E\x6ALoaded profile: \x1E\x01\x1E\x02WAR.lua\x1E\x01";
    const auto l = lac::ReadChatLine(loaded);
    Check(l.kind == lac::ChatKind::Loaded && l.detail == "WAR.lua", "'Loaded profile' with the file name, colours stripped");
    Check(lac::ReadChatLine("[LuAshitacast] Profile unloaded.").kind == lac::ChatKind::Unloaded, "'Profile unloaded.'");
    const auto nf = lac::ReadChatLine("[LuAshitacast] Profile not found matching: Me_WAR");
    Check(nf.kind == lac::ChatKind::NotFound && nf.detail == "Me_WAR", "'Profile not found' with what was asked for");
    Check(lac::ReadChatLine("[LuAshitacast] Failed to load profile: WAR.lua").kind == lac::ChatKind::LoadFailed, "'Failed to load profile'");
    Check(lac::ReadChatLine("[LuAshitacast] Error in profile function: HandleDefault").kind == lac::ChatKind::ProfileError,
          "a profile function error");
    Check(lac::ReadChatLine("[LuAshitacast] Safecall enabled.").kind == lac::ChatKind::Other, "another LuAshitacast line");
    Check(lac::ReadChatLine("Someone : Loaded profile: WAR.lua").kind == lac::ChatKind::None, "a player's line to be ignored");
    Check(lac::StripColours("a\x7F\x31" "b\x1F\x08" "c") == "abc", "0x7F and 0x1F pairs stripped");
}

static void Version(void)
{
    Check(lac::AddonVersion("addon.name = 'LuAshitacast';\naddon.version   = '2.14';\n") == "2.14", "version 2.14 from the addon file");
    Check(lac::AddonVersion("addon.version = \"3.0\"") == "3.0", "a double-quoted version");
    Check(lac::AddonVersion("addon.name = 'x'").empty(), "no version without addon.version");
    Check(lac::AddonVersion("addon.version = 2.14").empty(), "no version from an unquoted value");
}

static void Commands(void)
{
    Check(lac::LoadCommand("WAR.lua") == "/lac load WAR.lua", "/lac load WAR.lua");
    Check(lac::LoadCommand("my war.lua").empty(), "a name with a space refused (LuAshitacast splits on it)");
    Check(lac::LoadCommand("..\\x.lua").empty(), "a path refused");
    Check(lac::LoadCommand("").empty(), "an empty name refused");
    Check(lac::SlotCommand(0, true) == "/lac disable Main", "/lac disable Main");
    Check(lac::SlotCommand(15, false) == "/lac enable Back", "/lac enable Back");
    Check(lac::SlotCommand(16, true).empty(), "slot 16 refused");
    Check(lac::ForwardCommand("  toggle acc ") == "/lac fwd toggle acc", "/lac fwd toggle acc, trimmed");
    Check(lac::ForwardCommand("a\nb").empty(), "a newline refused");
    Check(lac::ForwardCommand("   ").empty(), "blank text refused");
    Check(lac::ProbeCommand("C:\\Ashita\\resources\\farplaneui\\luashitacast\\probe.lua") ==
              "/lac exec dofile([[C:\\Ashita\\resources\\farplaneui\\luashitacast\\probe.lua]])",
          "the probe in a plain long string");
    Check(lac::ProbeCommand("C:\\FFXI [x]]\\probe.lua") == "/lac exec dofile([=[C:\\FFXI [x]]\\probe.lua]=])", "a level-1 string around ']]'");
    Check(lac::ProbeCommand("C:\\dir]").rfind("/lac exec dofile([=[", 0) == 0, "a level-1 string when the path ends in ']'");
    Check(lac::ProbeCommand("").empty(), "no probe without a path");
    Check(lac::AllowAddSetCommand(true) == "/lac exec gSettings.AllowAddSet = true", "AllowAddSet on");
    Check(lac::DebugCommand(false) == "/lac debug off", "/lac debug off");
}

static void OldProbe(void)
{
    // A probe from 3.36 still reports a ChharLAC profile's state (chhar=, mode=): read as keys from another version.
    const auto r = lac::ParseReport("farplaneui-lac 1\nloaded=1\naddon=LuAshitacast\nchhar=1\nchhar.training=maybe\nmode=OffenseMode|Acc|Normal\n");
    Check(r.has_value() && r->profileLoaded && r->addon == "LuAshitacast", "an older probe's ChharLAC lines ignored");
}

static void AddSet(void)
{
    Check(lac::AddSetCommand("Idle") == "/lac addset Idle", "/lac addset Idle");
    Check(lac::AddSetCommand("TP_Acc") == "/lac addset TP_Acc", "underscores allowed");
    Check(lac::AddSetCommand("_x").empty() && lac::AddSetCommand("1st").empty(), "a leading underscore or digit refused");
    Check(lac::AddSetCommand("my set").empty() && lac::AddSetCommand("").empty(), "a space or an empty name refused");
}

static void EquipSet(void)
{
    Check(lac::EquipSetCommand("Idle") == "/lac set Idle" && lac::EquipSetCommand("Precast.Cure") == "/lac set Precast.Cure", "/lac set Idle, Precast.Cure");
    Check(lac::EquipSetCommand("a b").empty() && lac::EquipSetCommand("").empty() && lac::EquipSetCommand("a\nb").empty(), "/lac set refuses spaces");
}

static void Profiles(void)
{
    const std::vector<std::string> mine{"WAR.lua", "whm.LUA", "notes.txt", "WAR.lua", "bad name.lua"};
    const std::vector<std::string> above{"Me_WAR.lua", "shared.lua", "war.lua"};
    const auto list = lac::ListProfiles(mine, above, "Me", "WAR");
    Check(list.size() == 5, "5 profiles (no .txt, no duplicate, no name with a space)");
    if (list.size() != 5)
        return;
    Check(list[0].file == "WAR.lua" && list[0].characterFolder && list[0].autoLoad, "WAR.lua in the character folder, auto-loaded");
    Check(list[1].file == "whm.LUA" && !list[1].autoLoad, "whm.LUA listed, not for this job");
    Check(list[2].file == "Me_WAR.lua" && !list[2].characterFolder && !list[2].autoLoad, "Me_WAR.lua not auto-loaded when WAR.lua exists");
    Check(list[4].file == "war.lua" && list[4].shadowed, "war.lua above shadowed by WAR.lua in the character folder");

    const auto fallback = lac::ListProfiles({}, above, "Me", "WAR");
    Check(!fallback.empty() && fallback[0].file == "Me_WAR.lua" && fallback[0].autoLoad, "Me_WAR.lua auto-loaded without a character file");
    Check(lac::ListProfiles({}, {"x.lua"}, "", "").size() == 1, "files listed before login (no player, no job)");
}

int main()
{
    Report();
    ChatLines();
    Version();
    Commands();
    Profiles();
    OldProbe();
    AddSet();
    EquipSet();
    if (failures != 0)
    {
        std::fprintf(stderr, "luashitacast: %d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    std::puts("luashitacast: all checks passed");
    return EXIT_SUCCESS;
}
