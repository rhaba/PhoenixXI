/**
 * Farplane UI - LuAshitacast, managed from the settings window (no Ashita here, so it is tested headless).
 *
 * LuAshitacast (ThornyFFXI, MIT) is a separate Ashita v4 Lua addon. FarplaneUI never bundles or runs it:
 * it sends LuAshitacast's own /lac commands and reads back a short report. The report comes from
 * FarplaneUI's own probe (assets\luashitacast\probe.lua), run inside LuAshitacast with `/lac exec`, which
 * raises the plugin event kReportEvent with "key=value" lines (ParseReport).
 *
 * Everything here turns untrusted text (the report, chat lines, file names, what the player types) into
 * values or commands, and rejects what a /lac command can't carry.
 */

#ifndef FARPLANEUI_LUASHITACAST_HPP_INCLUDED
#define FARPLANEUI_LUASHITACAST_HPP_INCLUDED

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace farplaneui::lac
{
    // The plugin event probe.lua raises, and the first line of its report (the format's version).
    inline constexpr const char* kReportEvent  = "farplaneui_lac_state";
    inline constexpr std::string_view kReportHeader = "farplaneui-lac 1";
    // LuAshitacast raises this before it unloads itself (integration.lua).
    inline constexpr const char* kUnloadingEvent = "luashitacast_unloading";
    // A report is a few hundred bytes; anything far bigger is not ours.
    inline constexpr size_t kMaxReportBytes = 16 * 1024;

    // LuAshitacast's slot names, in its gState.Disabled order (constants.lua EquipSlots, 1-based there).
    inline constexpr size_t kSlotCount = 16;
    inline constexpr std::array<const char*, kSlotCount> kSlots = {"Main", "Sub",   "Range", "Ammo", "Head", "Body",  "Hands", "Legs",
                                                                   "Feet", "Neck",  "Waist", "Ear1", "Ear2", "Ring1", "Ring2", "Back"};

    struct Report
    {
        std::string version;     // addon.version ("2.14")
        bool profileLoaded{false};
        std::string profilePath; // gProfile.FilePath: LuAshitacast sets it only for a profile with OnLoad
        std::string profileName; // gProfile.FileName, same condition
        int sets{0};             // entries in gProfile.Sets
        bool debug{false}, safeCall{true}, allowAddSet{false};
        std::array<bool, kSlotCount> locked{};
        std::string addon; // addon.name of the addon that ran the probe ("LuAshitacast", or a fork's name)
    };

    // The probe's report, or nullopt when it isn't one (wrong header, oversized, a bad field).
    auto ParseReport(std::string_view text) -> std::optional<Report>;

    // What a LuAshitacast chat line says ("[LuAshitacast] Loaded profile: WAR.lua"), after the game's colour codes.
    enum class ChatKind
    {
        None,          // not a LuAshitacast line
        Other,         // a LuAshitacast line this page doesn't act on
        Loaded,        // detail: the file name
        Unloaded,
        LoadFailed,    // detail: the file name
        NotFound,      // detail: what was asked for
        ProfileError,  // an error in a profile function or /lac exec; detail: the text
    };
    struct ChatLine
    {
        ChatKind kind{ChatKind::None};
        std::string detail;
    };
    auto ReadChatLine(std::string_view line) -> ChatLine;
    // The line without the 0x1E / 0x1F colour pairs and 0x7F pairs the chat log carries.
    auto StripColours(std::string_view line) -> std::string;

    // addon.version from luashitacast.lua's text, "" when it isn't there.
    auto AddonVersion(std::string_view luaSource) -> std::string;

    // ---- commands (empty string: refused, nothing to send) ----------------------------------------
    // /lac load <file>: a bare file name (LuAshitacast's own argument parsing splits on spaces).
    auto LoadCommand(std::string_view file) -> std::string;
    // /lac disable|enable <slot> for kSlots[slot].
    auto SlotCommand(size_t slot, bool lock) -> std::string;
    // /lac fwd <text>: one line of printable text for the profile's HandleCommand.
    auto ForwardCommand(std::string_view text) -> std::string;
    // /lac exec dofile([[<probe path>]]): the path must fit in a Lua long string.
    auto ProbeCommand(std::string_view probePath) -> std::string;
    // gSettings.AllowAddSet, which LuAshitacast resets on every profile load.
    auto AllowAddSetCommand(bool allow) -> std::string;
    auto DebugCommand(bool on) -> std::string;
    // /lac addset <Name>, for the page's "Save what I'm wearing as" buttons: a set name LuAshitacast accepts.
    auto AddSetCommand(std::string_view setName) -> std::string;
    // /lac set <Name>: equips the set and holds it for LuAshitacast's default 3 seconds. A group's set by its dotted
    // name (Precast.Cure); no spaces, which /lac's argument parsing would split.
    auto EquipSetCommand(std::string_view setName) -> std::string;

    // ---- profiles ----------------------------------------------------------------------------------
    struct Profile
    {
        std::string file;        // the name /lac load takes
        bool characterFolder{false}; // config\addons\luashitacast\<Name>_<id>\ (else the folder above it)
        bool autoLoad{false};    // the file LuAshitacast loads by itself for this job
        bool shadowed{false};    // same name as a character-folder file, which /lac load finds first
    };
    // The .lua files of both folders, sorted, marked as LuAshitacast's AutoLoadProfile would pick: <JOB>.lua in
    // the character folder, else <Name>_<JOB>.lua in the folder above. Other files are left out.
    auto ListProfiles(const std::vector<std::string>& characterFiles, const std::vector<std::string>& rootFiles, std::string_view player,
                      std::string_view job) -> std::vector<Profile>;
} // namespace farplaneui::lac

#endif // FARPLANEUI_LUASHITACAST_HPP_INCLUDED
