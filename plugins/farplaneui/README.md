# FarplaneUI (Ashita v4 plugin)

<!-- staff-approval -->
## Approval by staff

| Version | Status | Reviewed by | Notes |
|---|---|---|---|
| 3.39 (released 2026-12-29) | Approved 2026-12-04 | Phoenix staff | The approval covers FarplaneUI as a whole, updates included. |

**Author:** Spongeh, building on the work of the XIUI creators (special thanks to Shuu for the idea of packaging many UI
elements into a single load). **Program:** Ashita v4 plugin (C++). **Type:** UI replacement.
<!-- /staff-approval -->

---

[![FarplaneUI in game (YouTube)](https://img.youtube.com/vi/kyqmKKoRliw/maxresdefault.jpg)](https://www.youtube.com/watch?v=kyqmKKoRliw)

**Video:** [FarplaneUI in game](https://www.youtube.com/watch?v=kyqmKKoRliw), recorded with an early version.

A complete interface for Final Fantasy XI on Phoenix, in one plugin: party, target, chat, minimap, timers, items,
equipment, treasure, quests and more, in dock layouts and themes you choose. It hides the game's own version of each
part it replaces, and puts them back when it unloads. What changed in each version is in [CHANGELOG.md](CHANGELOG.md).

## Install

Download it from the [3.39 release](https://github.com/rhaba/PhoenixXI/releases/tag/farplaneui-v3.39):

- **`FarplaneUI-Setup-3.39.exe`**, the installer. It finds your PhoenixXI folder and sets everything up. It isn't
  code-signed yet, so Windows may warn you about it; `SHA256SUMS.txt` in the release has its SHA-256.
- **`FarplaneUI-3.39.zip`**, the same files to copy by hand. `INSTALL.txt` inside has the steps.

This folder is the source of version 3.39. It has no DLL, and leaves out some files the downloads carry, because
they come from the game or from other people's add-ons:

- the Ember Glass DAT overlay (modified game files)
- the spell, ability and mob info icons
- the monster, resistance, NPC and skill-up data generated from the PhoenixXI server's data
- the fishing cue sounds, from the PhoenixTracker add-on

The plugin builds without them; the features that use them stay empty.

## Building from source

Visual Studio 2022 with Desktop development with C++, then from any shell in this folder:

```
pwsh -File tools/check.ps1
```

It builds the x86 Release DLL into `bin/` and runs the tests. One test, `skillup`, fails here because it reads the skill-up
data left out above. If `C:\PhoenixXI\plugins` exists, the build also copies the DLL there; to stop that, configure once
with `cmake --preset x86-Release -DFARPLANEUI_DEPLOY_DIR=`. The Ashita SDK headers are in `Ashita/plugins/sdk`; set
`ASHITA4_SDK_PATH` to that folder's full path.

## License

FarplaneUI's own code and artwork are under the MIT license in [LICENSE](LICENSE). Other people's parts are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

<!-- for-reviewers -->
## For reviewers

### What it sends to the server

| Packet | What it does | When |
|---|---|---|
| 0x0F1 | Cancels one of your status effects | You click its icon, or confirm it with the game's own cursor |
| 0x050 | Equips or takes off a piece of gear | You click or drag it |
| 0x029 | Moves an item between bags | You drag it or pick it from its menu |
| 0x03A | Sorts a bag | You press Sort |
| 0x028 | Drops an item | You choose Drop and confirm |
| 0x041 | Lots on a treasure pool item | You press Lot or Lot All |
| 0x042 | Passes on a treasure pool item | You press Pass or Pass All, or auto-pass does it (below) |

Moves, drops and sorts are spaced out. Incoming packets are only read, never changed, blocked or injected.

**Auto-pass** is the one thing it sends to the server without a click. It passes on a Rare item you already hold (on by
default), and on items you put on its list (empty by default). Both can be changed in its settings.

The crafting page shows recipes and doesn't craft: the code that could send a synthesis (0x096) is switched off when the
plugin is built (`EMBER_CRAFT_ALLOW_SEND` in `src/ember_craft.h`).

### Commands it types for you

- the chat line you typed, `/item` for an item you use, `/ta` for a party member you click, `/check` on Ctrl+C
- `/p` for a ready check you start or answer, and the channel you pick for a DPS report
- `/clock off` and `/clock on`, by itself, to hide the game's clock and bring it back
- `/lac` commands from the LuAshitacast page, when that addon is loaded

### Where it connects

Both are plain HTTPS downloads that send nothing about you or your character:

- `farplane.org/api/farplaneui/latest`: whether a newer version is out, once a day. `/fpui update off` stops it.
- `api.phoenix-xi.com/api/v1/server/guild-patterns`: today's guild items, once a day, only while World Info is open.

### Files

`SHA256SUMS` lists the SHA-256 of all 2961 files here except this page. Its own SHA-256 is `5de109fa8c428a1def1c7572f58b15180c52ad3c8a2c184ddf45f7b41a9063d4`.

`FarplaneUI.dll` 3.39, from either download, is `539879140dcafcc4b917a84092cd89534df83da8a01067cbaddd214ae194d878`.
