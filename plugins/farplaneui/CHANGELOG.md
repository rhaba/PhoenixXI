# FarplaneUI changelog

What changed in each version, newest first. The installer and the farplane.org guide show the current version's
section under "What's new", and the tour's first card lists its headlines.

## 3.40

### Added

- **Two dock themes with Farplane's own artwork: Flower field and Moonlit lake.** The landscape from Farplane's website
  rises out of the top of the dock, behind a thread of light, with the emblem beside the compass and a burning ring around the
  minimap. Flower field is dusk, in gold and orange. Moonlit lake is after dark, in teal. The party's own panel has the moon
  over the lake. HP bars turn amber at half and red when low, with marks at each quarter. Settings > Theme & Layout > Dock
  theme, or `/fpui theme flowerfield` and `/fpui theme moonlitlake`. The painting and the ring each have a switch there.
- **A dock theme that changes with Vana'diel's time.** Flower field by day, from 6:00, and Moonlit lake from 18:00. Off by default:
  Settings > Theme & Layout > Change with Vana'diel time, or `/fpui theme daynight`. Picking any theme turns it off.

### Changed

- **The icons beside a name are the game's own.** Linkshell pearl, away, looking for a party, bazaar, new adventurer, mentor,
  GM, level sync and the rest. FarplaneUI reads them from your game files, brightens them a little and colours the pearl as the
  game does. Our own stand in if the file can't be read.
- **The chat's text follows the UI scale.** `/fpui scale 1.2` enlarged the dock around it and left the text as it was. The
  chat's own scale, `/fpui scale chat 1.2`, is now for its text, tabs and typing line; drag its corners to size the panel.

### Fixed

- **F and numpad + reach the Sort box from your item list again.** 3.39 kept both keys from every game menu, so that they
  wouldn't move the cursor to the hidden chat log.
- **FarplaneUI leaves the screen when you log out.** On Ashita its panels stayed over the title screen, with the last
  character's map and bars, and covered part of its menu. They come back as the next character enters the world.
- **Each character keeps their own layout when you switch without closing the game.** On Ashita the second one got the
  first one's, and moving a panel then changed the first one's saved layout.
- **The arrows, Enter and Escape are the game's while FarplaneUI is out of sight.** With the tour or the panel editor open,
  it kept them in cutscenes and at the title screen, so the game's menu didn't answer and the tour went on unseen.
- **The dock makes room for a panel you make larger.** `/fpui scale minimap 1.25` drew the map over the DPS meter, and the
  equipment and the DPS meter came out of the dock altogether. The dock now grows upward for its largest panel, the chat
  gives up the width, and a scale there is no room for says how large the panel is shown.
- **A panel you moved and made larger stays on the screen.** It grew to the right and down only, past the screen's edge. It now
  moves back from the edge, and returns to its place at a smaller scale.
- **A larger UI's bars stay off the compass.** At `/fpui scale 1.5` the target bar covered part of the compass and cut the
  clock strip short in the Ember and Panels layouts. The bars over the dock are now narrowed to fit, as in Modern.
- **The chat stays at its newest line when its size changes.** Scaling the interface or the chat left the log a few lines
  up, where it stopped following new ones.

## 3.39

### Added

- **Skill-up Finder: which monsters can still raise a skill.** `/fpui skillup`, or Settings > Activities. Pick a weapon or
  magic skill to see the zones and monsters that still raise it, by Phoenix's own rule, and where they are on the map.
- **Everyone's name is FarplaneUI's now.** Your own, other players', NPCs' and pets' names used to stay in the game's
  letters. They now match the monster nameplates, in the colour the game gives them, with badges for linkshell, away,
  looking for a party, bazaar, mentor, GM and the rest. The game's own names show only with nameplates off.
- **Classic lettering for player and NPC names.** Slanted and widely spaced, like the game's own. Off by default: Settings >
  Nameplates > Player and NPC names, or `/fpui np lettering classic`.
- **A linkshell's pearl looks like one.** Beside the name, in the linkshell's colour, in a gold setting.
- **Network readout: bytes sent and received a second, and the connection's quality**, at the top right, always up. It
  replaces the game's own, which showed only with its main menu open. Move it in `/fpui edit`; `/fpui network off` gives
  the game's back.
- **Menu help: the open menu's title and what the chosen line does**, in a FarplaneUI panel at the top left. It replaces
  the game's two strips, and moves beside a game window it would cover. Move it in `/fpui edit`; `/fpui menuhelp off` brings the game's back.
  With Tsunagi's themed menus it stays away while their own panel shows the same words.
- **Tsunagi's themed menus keep clear of the tabs at the screen's edges.** FarplaneUI now tells them how wide the tabs are.

### Removed

- **Shadows no longer has "Ichi resets shadows".** It cancelled your Ni or San shadows by itself late in an Ichi cast, and
  FarplaneUI shouldn't act in the game for you. It was off unless you turned it on, and `/fpui shadows ichi` is gone with
  it. To replace those shadows, cancel them yourself before Ichi lands.

### Fixed

- **No more "EX DROP" alert each time you zone.** The server lists the whole treasure pool again after a zone, empty places
  too, and each one set the alert off. Only a new drop does now.
- **A party member who zones is no longer reported dead.** The server lists them with 0 HP until they arrive.
- **Players' and NPCs' names sit over their heads.** The game puts them over the spot a character stands on, so the name of
  someone who leans, sits or kneels was beside or far above their head. They hold still through jumps, emotes and fights.
- **Monsters far away have their full plate too:** level, difficulty and marks, as far as the game shows names. It used to stop at
  30 yalms. For fewer, lower Settings > Nameplates > Range.
- **Nameplates pass behind whoever stands in front of them**, as the game's names do. In a fight, the monster's plate used to
  cover the one fighting it.
- **F or numpad + in a game menu no longer stops the arrow keys.** They moved the game's cursor from the menu to its own chat
  log, which is hidden, so the arrows seemed dead until Escape. Typing an F in a game text box still works.
- **In Ashita, a nameplate no longer goes behind someone standing farther away.** Plates were drawn before the last characters
  of the scene, which then covered them.
- **FarplaneUI starts with a shorter freeze.** Every panel used to search the game's code for itself when FarplaneUI loaded.
  They now share one search, which takes 0.05 s instead of 0.2 s. Panels also share one reading of each server packet, so
  two of them can't read the same packet differently.
- **The dock takes a tenth of the time to draw.** Its 60 drifting pyreflies were drawn as about 5,000 separate pictures,
  5 ms of every frame. They are now drawn together and look the same.
- **Fishing shows one bar, FarplaneUI's.** With a fish on the line the game's own "Fish" bar came up too, and its player
  plate behind the dock. Both stay hidden while the fishing bar is on, and "Keep the fish gauge" is gone from the settings.
- **Corsair rolls show Phoenix's own numbers.** The Rolls panel and the roll timers used today's retail values for rolls that
  differ in the level 75 era: Ninja Roll on 4 said +40 evasion where the server gives +25. Ten rolls and their job
  bonuses are corrected. The bonus still counts main jobs only.
- **Names no longer show twice in Tsunagi.** Tsunagi changes how the game draws names too, and FarplaneUI stood back, so
  the game's name stayed under FarplaneUI's. Now both work together: with nameplates off, names look as you set them in
  Tsunagi.
- **Addons can read `/check` answers again.** With the chat window open, FarplaneUI kept the server's answer to itself, so
  any other plugin or addon waiting for it got nothing. The chat window still shows one line for a check.
- **The DPS meter counts each hit once.** When the connection hiccups the server sends its last packet again, and the
  meter could count a hit in it twice. Kills, XP per hour and combat text had the same problem.
- **The DPS meter counts your counterattacks.** They go with your melee damage.
- **The set editor's item list starts with real gear.** It listed the game's unused item numbers first, as rows of dots.
- **The quest panel stops asking you to zone.** Once the server has sent your quest log, it says you have no quests under
  way that it knows, instead of telling you to zone again.
- **No more orange line beside the dock.** In the Modern layout the old band's accent line crossed the gap to the right of
  the dock.
- **Respawn timers leave once the monster is back up.** A placeholder's row stayed for 10 minutes after its respawn, marked
  "(closed)". It now says "(may be up)" and goes after 30 seconds. A row shows only the NM's name; hover it for the placeholder.
- **Ctrl + mouse wheel zooms the minimap again in Tsunagi.** Tsunagi gave the wheel to the minimap's window without telling
  the minimap, so nothing happened.
- **Typing in a game menu no longer shows up in the chat window.** Entering a delivery box recipient, for one, also
  showed the name in the chat window's input row as "Game input", with a yellow message about the game's chat input.
- **Space after a craft opens the chat window's input line.** With the craft result still up, it opened the game's own
  chat bar instead.
- **The side buttons no longer cover the game's menus.** A button over one of the game's own menus steps aside while that
  menu is open, so the menu's right edge can be read and clicked. The button of a panel you have open stays.
- **Using a crystal in the Items window opens synthesis.** It was sent as an ordinary item, which the server refuses. With
  Tsunagi's themed menus the synthesis window opens with that crystal; without them the game's item list opens to pick it.
- **The Items window sorts in the game's own order.** Crystals, keys, medicines and food, weapons, armor, then materials.
  Only crystals had their place before, and the rest went by item number, which put many materials ahead of food and gear.
- **The Items and Equipment windows show who signed an item.** Point at a signed piece: its maker's name is in square
  brackets, in large letters at the bottom right.
- **The game's target box stays hidden.** It came back for doors, counters, home points and other objects, and while you
  talked to somebody, though the target bar names them. With the target bar off, it still shows for those.
- **The game's cursor is over your target again.** Hiding the target box took it, and the sub-target's cursor, away. The box
  now goes off the screen instead, so the game still draws both.
- **The target bar names your Mog House door.** It said "No target", as the game keeps that door out of its list of
  characters and objects. The name is the one the game's own target window has. It also shows what you're picking when a spell or item asks for a target and you had none.
- **The Rolls panel has its background in a small party.** In the Modern layout, with one or two in the party, it had none.
- **Editing a macro no longer moves to the chat window.** A macro line starts with a slash, so its text was taken for a chat
  command and the game's field was closed. On Tsunagi, the text shows in the macro editor instead of the chat window.
- **The outline round a monster follows its outer edge only on Tsunagi.** Each piece of the model had an outline of its own,
  with lines across the monster's body.
- **The 3D target ring works on VanaCore's DirectX 11 and 12 renderers.** FarplaneUI didn't recognise them and kept
  the flat ring. There, the 3D extras wait until the game has finished the scene: drawn earlier, they could leave
  characters without VanaCore's shadows for a frame, which flickered while you had a target.
- **Chat lines have the game's font colours on Tsunagi and VanaCore.** They change the start of the game function
  FarplaneUI found those colours by, so it used its own stand-in colours instead.
- **Nameplates stay sharp while you move with DLSS on, on Tsunagi and VanaCore.** They were drawn into the small
  picture DLSS scales up, which smeared the text. They now go over the full-size picture, as the game's names do.
- **The chat stays up while Tsunagi's themed menus are open.** It made room for the game's own menu, which those hide.
  It still does for a game menu you can see.
- **Nameplates show a monster's own level and difficulty once you /check it or widescan.** They only had the level range
  from the mob data and rated every monster as the strongest in it, so a level 1 Ding Bats read "LV 1-4 TOUGH". The
  target ring, target bar and magic badges use its own level too. It's forgotten when the monster dies, or after five
  minutes out of sight, as the next one to spawn there can be another level.
- **Other addons keep their own font and icons.** FarplaneUI made its font the default for every plugin's and addon's
  windows, and it has no icons, so buttons in Tsunagi's own windows and its auction house showed none.

## 3.38

### Fixed

- **The set editor's Delete button can be reached again.** The buttons above the list of sets (New, From worn,
  Duplicate, Rename, Delete) sat on one line wider than the list, so Delete was cut off the edge. They now wrap
  onto a second line when they don't fit.

## 3.37

### Added

- **LuAshitacast's sets, edited in game, in one set editor.** `/fpui sets`, **Edit sets** on the LuAshitacast
  page, or Settings > LuAshitacast > Sets opens your profiles' sets as the equipment grid, grouped by kind, with an
  item picker (bag, owned, job, level, search) you click or drag from, priority lists you can reorder, a comparison
  with another set or what you're wearing, and a list of the gear you don't own. Equip a set (`/lac set`), fill it
  from what you're wearing, edit its Lua by hand, or create one from Rag's profile for your job. It finds broken
  profiles (unknown items, misnamed slots, duplicate sets, files that don't load) and fixes them with a click.
  Nothing is written until you Save, which checks the file loads, backs up your folder first and reloads the
  profile; Undo and Redo work until then.
- **Rag's profiles for LuAshitacast.** Settings > LuAshitacast > New profile offers FarplaneUI's starter, Rag's
  profile for your job (18 jobs, from yzyii's luashitacast, MIT, shipped with FarplaneUI; made for HorizonXI's 75 era)
  or LuAshitacast's blank one. Rag's copies the profile and its `common\` files into your character folder, keeps any
  `common\` file you already have, and switches off the profiles' "read the instructions" reminders in the copies it
  writes. **Before it loads** then lists what to set by hand (Fast Cast, MaxMP, PacketFlow, HorizonXI-only gear), each
  with a button that opens the file. Replacing an existing profile backs up your folder first and asks twice.
  With **Create when missing** on, a job with no profile now gets Rag's profile by itself (a blank one only for
  SCH, DNC, GEO and RUN, which Rag's doesn't cover).

### Removed

- **GearSwap.** FarplaneUI no longer runs Windower's GearSwap: Settings > GearSwap, `/gs`, `/gearswap` and
  `/fpui gearswap` are gone, and Setup removes the GearSwap it installed in `resources\farplaneui\gearswap\`. Use
  LuAshitacast, Ashita's own gear swap addon, which FarplaneUI manages under Settings > LuAshitacast (profiles, sets,
  backups). Your GearSwap files in `config\farplaneui\gearswap\` are left where they are, for reference.
- **The ChharLAC controls.** The LuAshitacast page no longer sets a ChharLAC profile's modes and Auto-SIRD or
  switches its skill-up trainer and auto-ranged. ChharLAC profiles in your LuAshitacast folder keep working; send
  their commands with `/lac fwd`.

### Fixed

- **The LuAshitacast page reads LuAshitacast again.** Its probe script had a typo in its opening comment, so
  LuAshitacast refused it ("unexpected symbol near ')'") and the page couldn't show the addon's state.
- **Settings lists LuAshitacast under Gear & Items.** It had landed under System.

## 3.36

### Added

- **Manage LuAshitacast from Settings.** A LuAshitacast page shows whether the addon is loaded and which profile it
  has, lists your profile files to load, reload, create or open in your editor, locks and unlocks gear slots, and
  switches its debug and safe-call modes, all by sending LuAshitacast's own `/lac` commands. LuAshitacast stays its own
  addon; FarplaneUI doesn't bundle it. `/fpui luashitacast status` says the same in chat.
- **A LuAshitacast profile for every job, from the settings page.** When a job has no profile, FarplaneUI says so
  once and Settings > LuAshitacast can create one: FarplaneUI's starter (Idle, TP and Resting by status; Precast,
  Midcast, WS, Ability and Ranged on those actions) or LuAshitacast's blank one. Fill it with "Save what I'm wearing
  as". Replacing a profile you already have backs up your whole profile folder first, says where, and asks twice;
  the Backups card restores one file or everything.
- **ChharLAC profiles get their own controls.** With a ChharLAC profile loaded, the page sets its modes and Auto-SIRD,
  and has switches for its skill-up trainer and auto-ranged, with their state shown. Those two play for you, which
  many servers forbid: check your server's rules first.

## 3.35

### Added

- **Pin the Tracker open and put it anywhere.** The pin in its header keeps it open while you fish or dig (Esc and the
  other side panels leave it alone) and lets you drag it by its header anywhere on screen. Click the pin again to put it
  back on the rail, or type `/fpui tracker pin` / `/fpui tracker unpin`.
- **A tour of what's new after each update.** The first time each character logs in on a new version, a short tour
  walks through that version's highlights: for 3.35, the Phoenix Winter theme, the Panels layout and switching panels
  off. Its first card, and the welcome tour's, lists the version's patch notes. "Show me" opens Settings at that page. `/fpui tour new` shows it again. The welcome tour for new characters
  now covers dock themes, layouts and switching panels off too.
- **An alert when a fishing cast comes back empty.** A "No catch" banner and a sound when nothing bit, the fish got away,
  or your line or rod broke; not when you reel in on purpose. Turn it or its sound off in Settings > Chat & Alerts >
  Alerts > Fishing, or with `/fpui alerts fishing off` and `/fpui alerts fishing sound off`; `/fpui alerts test fishing`
  shows a sample.
- **Switch panels on and off from one place.** Settings > Look & Layout > Panels lists every FarplaneUI panel with its
  on/off switch: chat, minimap, DPS meter, bag gauges, party, gear grid, target bar, cast bar, XP bar, resting, compass
  and clock, and timers. In `/fpui edit`, each panel's label has an eye that does the same. A hidden panel leaves its
  place empty; the others don't move.
- **A fifth dock theme, Phoenix Winter** (`/fpui theme winter`, or Settings > Theme & Layout > Ember Dock > Dock
  theme). Night-blue panels with ice-blue edges and frost-white text, in the colours of the Phoenix server's winter
  site, icicles along the top of the dock, pop-outs and Settings, and an ice-blue bar on the Timers and cast bar.
  Titles are in Cormorant Upright; text and numbers stay Inter and Oxanium. Its art is our own (`tools/gen_winter_dock.py`).
- **The Timers groups can be moved in `/fpui edit`.** Your recasts, party abilities, party buffs and respawns each show
  there as a labelled box, as tall as the group's most rows, even while it has no timers. The drag handles and the
  position sliders on the Timers page still work too.
- **Choose the dock's layout apart from its look.** Settings > Theme & Layout has a new Dock layout choice, or type
  `/fpui dock ember` or `/fpui dock modern`. Ember keeps the party in the dock; Modern gives it its own frame at the
  right. Every dock theme works in both, so Metalworks can have the party frame, and Whitegate can do without it.
- **A third dock layout: Panels.** `/fpui dock panels` (or Settings > Theme & Layout > Dock layout) takes the dock away:
  the chat, map, DPS meter, party and equipment each get a frame of their own, in any dock theme's art. They start where
  the dock had them; move them anywhere with `/fpui edit`. The compass, the COR rolls and the side rail follow them.
- **Three starting arrangements for the Panels layout:** Dock, Corners and Party left. Type `/fpui dock panels dock`,
  `corners` or `left`, or use the buttons in Settings under Dock layout. Undo in `/fpui edit` puts your own places back.
- **The resting and XP bars can be moved and widened** with `/fpui edit`, as the target bar can, in every dock layout.
- **In the Panels layout, your own status icons can leave the party.** Drag "Your status icons" in `/fpui edit` to put
  your line of icons anywhere; the other members' stay beside the party.
- **The layout editor works on the dock's panels in the Modern layout.** Drag or resize them with `/fpui edit`, as in
  Ember. A party frame you move keeps its bottom edge and still grows upward as members join.

### Changed

- **`/fpui edit` frames the side tabs.** Each rail's tabs and the grip above them sit in a labelled frame, like the
  other panels, so it's clear the grip moves them together and a single tab is dragged to reorder it.
- **The Timers, cast bar and fishing bar wear the dock theme's bar.** A framed bar with the theme's fill: ember for
  Brass, misty for Crystal, a scrolling hatch for Metalworks, gilded for Whitegate. Each bar keeps its own colours
  (spell types, short timers red). The Bar Style page and the Timers' Bar look choice are gone; the HP, MP, TP, points,
  ticks, enemy list and alliance bars keep their classic look.
- **Every side tab starts on the right**, Treasure Pool and DPS Meter included. A tab you had moved stays where you put
  it. In `/fpui edit`, drag the grip above a rail's tabs to slide them up or down.
- **Two settings pages have clearer names:** Frame & Font is now FPS & Font, and Chat is now Chat & Font.
- **The Colour theme setting is gone** from Settings > Theme & Layout, with `/fpui theme <colour theme>`. The dock
  themes set the colours now. The few the old setting still coloured (low-HP red, chat's fallback text) use the
  default theme's.
- **The Ember and Modern themes are now called Brass and Crystal**, as Ember and Modern are the layouts' names. Your
  screen stays as it was. `/fpui theme ember` and `/fpui theme modern` still work, and set both the look and the layout.
- **Choosing a dock theme changes only the look.** Crystal (formerly Modern) and Whitegate no longer bring the party
  frame with them: choose the Modern layout for it.
- **Each dock layout keeps its own panel places.** Moving a panel in one no longer moves it in the other. What you have
  placed already stays: the target bar, cast bar and alerts in both layouts, the dock's panels in Ember. If you update
  while in Modern, a dock panel you had only slid sideways in Ember goes back to its usual spot.
- **A layout saved with `/fpui layout save` remembers the dock layout**, and loading it switches to that. Ones you saved
  before load into the dock layout you are in.

- **The UI scale sizes the dock as a whole**, in both layouts. If your UI scale isn't 100%, the dock is now taller or
  shorter to match. Where a larger dock would not fit your screen, it stops at the size that does. A dock panel you had
  only slid sideways goes back to its usual spot the first time.

### Fixed

- **The grip that slides the side tabs up and down keeps its place.** It was back at the top after a reload.
- **Skillchain suggestions offer only weapon skills Phoenix has.** The game's list includes later skills it never
  grants; the suggestions now leave out the Abyssea-era skills (Tornado Kick, Aeolian Edge and the other 290 and 300
  skill ones), the Empyrean and Ergon skills, and everything after. Relic, mythic and merit skills are still offered.
- **The Corners arrangement no longer puts the minimap over the game's menu.** It sits at the top right, left of the
  Commands menu and the side tabs.
- **Utsusemi shadows circle all the way round again with Phoenix Lighting on.** The half behind your character was
  lost, so only the front half showed and the count was hard to read. It now draws with the target ring, still hidden
  where your body is in front of it.
- The mouse pointer no longer disappears in `/fpui edit`, so you can see what you're about to drag.
- With a UI scale over 100%, the dock's panels no longer run into each other and off the bottom of the screen.
- A character with nothing saved yet starts with every panel in its usual place, not where the last character had them.

## 3.34

### Added

- **A third look for the dock: Metalworks.** `/fpui theme metalworks` (or Settings > Theme & Layout) gives the dock
  riveted gunmetal plates, square corners and oxide red, with the layout you know from Ember:
  - The party's HP bars have marks at 25, 50 and 75%, and the percentage turns yellow, orange and red at those points.
  - The map shows through a round window with a steel ring.
  - Names, headings and numbers have their own typefaces, Barlow and Asap.
- **A fourth look for the dock: Whitegate.** `/fpui theme whitegate` (or Settings > Theme & Layout) gives the dock
  aubergine lacquer with turquoise and saffron edges, and arched buttons:
  - A band of Aht Urhgan star tiles runs along the top of the dock, the pop-out panels and Settings.
  - The party has its own tall frame at the right, which grows as people join. The HP percentage turns yellow, orange
    and red at 75, 50 and 25%.
  - Names, headings and numbers have their own typefaces, El Messiri and Cairo.

  `/fpui theme ember` goes back from either.

## 3.33

### Fixed

- **The minimap and compass show the right grid square.** They could be one letter or number too high, such as I-8 when
  the game's map put you in H-8.

## 3.32

### Changed

- **Settings are grouped by what they do.** The sidebar has ten groups, from Look & Layout to System, instead of three.
  A new Theme & Layout page holds the colour theme, the Ember Dock options (they were in Chat) and Reset layout (it was
  in Background & mask). Your saved settings stay as they are.

### Fixed

- **Ctrl+E and Ctrl+I freezes.** The first save after installing or updating FarplaneUI still handed every setting
  Ashita hadn't seen to it one by one, hundreds of them after an install, and on some PCs that stopped the game for
  seconds. Saving settings no longer goes through Ashita at all.
- **Ctrl+R replies to a tell with a game menu up.** The key did nothing while the game had a menu open, and the macro
  bar that Ctrl brings up can count as one. Ctrl+S, T, P and L work then too.

## 3.31

### Fixed

- **Walls hide quest markers, nameplates and the target ring with Phoenix Lighting.** In 3.3, with the Phoenix
  Lighting plugin loaded, they showed through walls. They're hidden behind walls again, and nameplate text stays sharp.

## 3.3

### Changed

- **The PhoenixXI launcher loads FarplaneUI.** Turn FarplaneUI on in the launcher to start it with the game. Setup no
  longer adds `/load farplaneui` to `scripts\default.txt`: with the launcher's line too, FarplaneUI was loaded twice.
  When the launcher loads FarplaneUI, Setup removes the line an earlier Setup added.

### Fixed

- **Tell banners show the whole message.** The first character of every tell was missing, and a one-letter tell came
  through blank.
- **Nameplates and the target ring show with Phoenix Lighting.** With the Phoenix Lighting plugin loaded, monsters'
  names vanished within nameplate range and targets had no ring. While it's loaded, nameplates and the ring draw flat
  on the screen, so walls don't hide them.

## 3.2

### New

- **Reset the layout.** `/fpui reset layout`, or Settings, Background & mask, General, Reset layout (click Reset, then
  Confirm), puts every panel back as it ships: shown, docked, in its place, and the layout editor's moves undone. Theme,
  colours and other settings stay. If the Modern theme shows the party in the dock instead of its own frame, or a panel
  floats where it shouldn't, this puts it right.

## 3.1

### New

- **A second look for the dock: Modern.** `/fpui theme modern` (or Settings) switches the dock to the Modern
  theme: navy glass and gold trim cut from the Modern UI art, a compass rose whose letters turn with the camera,
  framed status bars, and its own layout. The party leaves the dock for its own frame at the bottom right, only as
  tall as the party and growing upward as members join, with a "PARTY (n/6)" tab, the leader's star, each member's
  jobs and levels, and HP, MP and TP bars with their values. The equipment grid and gil sit at the dock's right end.
  The COR roll tracker stands on the party frame's top edge. `/fpui theme ember` goes back. In Modern, the layout
  editor and UI scale don't move or resize the dock panels yet.
- **Your own font colours, per theme.** Settings, Chat, Ember Dock sets the text, secondary text and hint colours;
  Settings, Chat, Colors sets each chat line (say, shout, yell, tell, party, linkshell, linkshell 2, emote, battle
  lines and more). Each theme keeps its own. **Game** puts a line back to the game's own colour, including any you
  changed in the game's Config.

### Changed

- Text in the dock is the game's white by default.

### Fixed

- **Renaming a macro book works again.** The chat window took over the game's name field and sent the name to chat.
  Space and / in a game menu now stay the menu's too.

## 2.9

### New

- **`/fpui chat trace` records what the chat window did, for bug reports.** It writes the log keys, Enter and Escape,
  and each step of moving a game input (such as a tell from the search window) into the chat window, with times, to
  `logs\farplaneui_chat_trace.log`. Turn it on, reproduce the problem, turn it off and send the file. It never
  records what you type. `/fpui chat enterlog` still works.
- **Shadows on your party members.** Turn on Settings, Shadows, Style, Party members (or `/fpui shadows party on`)
  to see each party member's Copy Image count on them, in its own style: pips above the head by default. The game
  shares buffs only for your own party, so alliance members and other players can't be shown.

## 2.8

### Fixed

- **F, F with no effects up no longer opens the game's chat log.** With nothing on you to cancel, a second F (or
  numpad +) used to wake the game's own log over the chat window. It now does nothing, like the game.

## 2.7

### Fixed

- **Sending a tell from the search window goes through the chat window.** Choosing a player in `/sea` results and
  sending a tell opened the game's own input bar, which lagged and was slow to send. FarplaneUI now takes the
  `/tell Name ` the game puts there, closes the game's bar and opens its own input line with it.
- **The chat key trace no longer records what you type.** `/fpui chat enterlog` wrote every key you pressed to its
  log file, including text typed into chat. It now writes only F, numpad + and Enter.
- **The expanded log keeps clear of the chat window when it sits high on the screen.** With the input line open and
  the chat window near the top, the log covered it. The log now goes below the chat window when there is more room
  there.
- The expanded log's opening animation runs at the same speed at low frame rates. Below 20 fps it used to take
  longer.
- With the kill counter off, `/fpui dps kills <n>` and `kills reset` no longer change the hidden count. They tell you
  the counter is off.
- The fishing clip's Change button tooltip shows the clip that actually plays.

## 2.6

### Fixed

- **Monster levels and resistances follow PhoenixXI's own layouts.** Where Phoenix replaced or re-levelled monsters,
  the target bar and nameplates showed nothing or the retail numbers. King Ranperre's Tomb's Tomb Worms (60–62) and
  Dire Bats (62–64), for example, had no levels or resistances at all. Thousands of spawns across the game now use
  the server's levels, and their resistances and drops are matched to the name the game shows.
- The monster details window is titled with the name the game shows.

## 2.5

### New

- **Turn the kill counter off.** The Kills row in the damage meter's side window has a "Count" switch, the damage
  meter settings have a "Kill counter" switch, and `/fpui dps kills off` does the same. Off stops counting and hides
  the count from the meter's header; the side window keeps just the switch. Your count is kept for when you turn it
  back on.

## 2.4

### New

- **Expanded chat log, like the game's.** F then Enter, or numpad + then Enter, opens the full-height log. It grows
  out of the chat window, the rest of the screen dims behind it, and Escape folds it back. Read back through old chat
  with the arrow keys (a line), Page Up / Page Down (a page), Home (the top) and End (the latest line), or the mouse
  wheel. After F, a hint shows what Enter does. The animation and the dim can each be turned off in the Chat
  settings.

### Fixed

- The chat window no longer shows through the expanded log. Opening the input line while the log is expanded puts
  the input below it.

## 2.3

### Fixed

- **Fishing sound cues play out of the box.** The "fish on" and "release it" clips now come with FarplaneUI. Before,
  they were only found if the PhoenixTracker addon was installed, so the cues were silent for most people. The clips
  are from PhoenixTracker, by Skold, Grimwald and Slowed.

## 2.2

### Fixed

- **F, F, Enter cancels a buff again.** With F kept away from the game's chat log, pressing F twice no longer reached
  the status icons. It does again: F, F moves the game's cursor onto your status icons, and Enter cancels the
  selected effect, such as Sneak, Invisible or Utsusemi shadows. F then Enter still opens the expanded log.

## 2.1

### Fixed

- **Ctrl+I / Ctrl+E freezes, for real this time.** 2.0 moved the settings file write to the background, but each
  save still handed all ~630 settings to Ashita one by one, and on some PCs that alone took seconds. Now only the
  settings that changed are passed on, so opening a window hands over one. The performance log (`/fpui perf`)
  shows each part of a save separately.

## 2.0

### Fixed

- **Long freezes when changing a setting or opening a window.** Saving FarplaneUI's settings could stop the game for
  10 seconds or more on some PCs, as the settings file was rewritten once for every setting. It's now written once,
  in the background, so the game doesn't wait for it.

### Changed

- **Update without closing the game.** Setup no longer asks you to close Final Fantasy XI. If FarplaneUI is loaded,
  it asks you to type `/unload farplaneui` first, then you type `/load farplaneui` when it's done.

## 1.9

### New

- **Kill counter on the DPS meter.** The meter's side window has a Kills row: type a number to start from, and each
  monster you (or your pet) defeat adds one. Turn on "Party kills" to count your party's kills too. The count is kept
  across log-outs. `/fpui dps kills 250` sets it from chat, and `/fpui dps kills reset` clears it. The docked meter
  shows the count in small text next to its buttons.

### Changed

- **Party and alliance frames name the zone.** A member in another zone shows the zone they're in, such as "Port
  Jeuno", instead of "other zone".

## 1.8

### Fixed

- **Items window: Sort works like the game's.** Sort merges partial stacks and lists the bag in the game's own
  order: crystals first, then everything else by item. Before, only the stacks were merged, so the button often seemed to do nothing. New items
  go at the end until you sort again, and every bag is sorted again after a zone.

## 1.7

### Fixed

- **Auto-translate list and the arrow keys.** With the list of phrases open in the chat line, Down and Up now move
  through it (as Tab and Shift+Tab do) instead of bringing back earlier lines.
- **The auto-translate list stays in front.** It could open behind the chat log, out of sight.

## 1.6

### Changed

- **Songs: who missed the recast.** When a song is recast and someone was out of range, they get a row of their own
  on the Timers panel, such as "Mage's Ballad II · Duck", and the refreshed row shows the new time. Before, the one
  shared row kept counting down their old song, so it looked as if the recast hadn't taken.

## 1.5

### Changed

- **Ready Check redesign.** Thumbs up / thumbs down buttons replace Yes / No, and a close X in the top right replaces
  the Close bar. Your answer stays lit and you can still change it. Members sit in fixed columns, so "Not ready" no
  longer runs into the job. For macros: `/fpui ready up`, `/fpui ready down`, `/fpui ready close` (closing doesn't
  answer). Still compatible with XIUI over party chat.

### Fixed

- **XP strip reset button.** Clicking it now asks to confirm, and Shift-click resets straight away; before, neither did
  anything. Every reset now says so in chat.

## 1.4

### New

- **Corsair rolls on the Timers panel.** Every Phantom Roll on each party member gets a timer with the number it's on,
  such as "Chaos Roll (11)", so a Corsair can keep track of more than two rolls across the party. Hover a row for the
  roll's effect at that number. A Double-Up starts the timer over and a bust removes it.
- **Roll job bonus.** When the roll's job is in your party (a Warrior for Fighter's Roll, a Samurai for Samurai Roll, and so
  on), the Corsair panel and the roll timers include the bonus, such as "+17% Dbl Atk  WAR+6". Hover a roll to see
  whether it applied, or what that job would add.
- **Ember Glow.** Your target gets an outline around its own model, in its nameplate's colour, with a softer outline
  for the sub-target. Monsters attacking you (or, if you choose, every monster nearby) get a faint one. Walls still hide
  it. `/fpui np glow` turns it on or off. `/fpui np glow who target|attackers|all`, `width`, `bloom`, `quality`,
  `alpha`, `range`, `text` and `color` adjust it, and the Nameplates settings have the same options. The ground ring
  isn't drawn under a monster the outline is on; if the outline can't draw on your setup, the ring stays.

- **Update notice in the alerts window.** When a newer FarplaneUI is out, a banner says so once for that version, as
  well as the chat line. It has its own on/off, sound and time under Alerts in the settings, or `/fpui alerts update off`.

### Changed

- **Nameplates hide behind walls and floors**, like the quest pins, instead of showing through them.
- **No doubled target info.** When your target has a nameplate, the name pill, resist chips and HP readout under its
  ring are left out, since the plate shows them. Targets without a plate (players, NPCs, out of plate range) keep them.
- **Lighter nameplates.** The box behind the name is gone. The name has a soft glow instead, so it stays readable
  without covering the scene.

## 1.3

### New

- **Keys for the side panels**, for playing without the mouse. **Ctrl+Shift+T** Treasure pool, **D** DPS meter,
  **R** Tracker, **Q** Quests, **C** Craft guide (press again to close). **Ctrl+Shift+N** and **Ctrl+Shift+B** step
  through the panels, **Ctrl+Shift+X** closes them all, and **Escape** closes the newest. The keys only work while the
  chat line is closed. `/fpui keys` lists them and `/fpui keys set quests alt+q` changes one.

### Changed

- **Nameplates are on by default**, in FarplaneUI's own fonts, replacing the game's monster names. `/fpui nameplates off`
  turns them off, and that choice is kept.

## 1.2

### Fixed

- With the HeadsUp plugin loaded, FarplaneUI couldn't move the game's command menu, so it stayed in the game's spot
  over the chat box. It now goes where you put it again, whichever plugin loads first.

## 1.1

### New

- **Windows installer.** FarplaneUI now installs with a normal Setup program instead of a zip. It finds your PhoenixXI
  folder by itself (or lets you browse to it), sets up the DAT overlay in XIPivot, adds the load line, and installs the
  Visual C++ runtime if it's missing. Uninstall from Settings > Apps puts everything back.
- **Update notice.** Once a day FarplaneUI asks farplane.org whether a newer version is out and tells you in chat.
  `/fpui update` opens the download page; `/fpui update off` turns the check off.
- **World Info, redesigned.** Click the weather icon at the right end of the clock pill (or type `/fpui world`):
  - **Weather:** your zone's next five days, and every zone that can roll an element today or tomorrow, with an
    "Open zones only" filter.
  - **Guilds:** every guild shop's hours, open or closed, and when that changes; today's guild point turn-ins grouped
    by rank, with yours highlighted.
  - **Travel:** every airship, boat, manaclipper and barge, boarding first, with departure times in Vana'diel and your
    own clock.
  - **Calendar:** Vana'diel time, the moon, race-specific gear this week and next, conquest and daily resets, and
    your home point.
- **World Info in chat:** `/fpui world where ice`, `next jeuno`, `shop smithing`, `rse`, `moon`, `conquest`, `time`,
  `homepoint`.
- **Home point** in the zone pill's tooltip.
- **Time to level** on the points strip, after XP/hr: "lvl in 1:25".
- **Respawn timers.** When a placeholder dies near you (anyone's kill), the Timers panel counts down to its respawn
  window and shows which NM it can pop. `/fpui recast respawns on|off|clear`.
- **Fishing bar.** With the game's party window hidden, its fatigue gauge was hidden too. FarplaneUI now shows its own
  in the cast bar's place while a fish is on the line: the fish's live stamina, time left, and gold arrows.
  `/fpui fishbar on|off|status`.
- **The compass folds while you fish**, like the game's, and opens again when you can cast.
- **Magic land chance on the target bar.** Targeting a monster shows how its resistances change your odds per
  element, such as "Fire +12%" or "Ice -20%", or "Dark resists" when it auto-resists. Hover a badge for the details.
  It compares against a neutral monster and doesn't account for your gear.
- **NPC details.** Target a shopkeeper or an NPC that takes trades and press **Details** to see what they sell, with
  prices (or "prices vary" where fame or nation rank sets them), and which items they take in trade.
- **Nameplates.** Labels over the monsters around you, coloured by what they'll do: red will attack you, green won't,
  orange or gold for notorious monsters, purple for placeholders. Each shows its level and a mark for linking or true
  sight, and they replace the game's own monster names. Turn them on with `/fpui nameplates on`.
- **The target ring takes the nameplate's colour** for an unclaimed monster, so you can see at a glance whether it
  will attack.

### Changed

- The clock pill's separate World Info button is gone; the weather icon opens World Info instead, which gives long
  zone names their room back.
- World Info scales with your screen resolution, and its buttons and tabs are bigger and easier to hit.
- `/fpui worldinfo` is now `/fpui world` (the old name still works).

### Fixed

- Clicking through World Info's tabs could crash the game on the Guilds tab.
- Guild turn-ins sometimes paired the wrong normal and high-quality items.
- Unloading FarplaneUI could freeze the game for up to half a minute when a website was slow to answer.
