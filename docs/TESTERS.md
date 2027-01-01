# OpenYR play-test notes

Beta 38 (experimental)

OpenYR is an open-source rebuild of the Red Alert 2: Yuri's Revenge engine. It plays Yuri's Revenge
with a higher frame rate, map zoom, new menus and larger matches. It contains no game files, so you
need your own copy of Yuri's Revenge.

This is a test build, so expect bugs. Please report anything that breaks, looks wrong or behaves
differently from the original game.
[Reporting a problem](#reporting-a-problem) says what to send.

- [Install](#install)
- [Start playing](#start-playing)
- [What changed in Beta 38](#what-changed-in-beta-38)
- [What to try](#what-to-try)
- [Multiplayer](#multiplayer)
- [Reporting a problem](#reporting-a-problem)
- [Known issues](#known-issues)

## Install

You need 64-bit Windows and Red Alert 2 with Yuri's Revenge installed. A game you own but have not
installed is not enough: install both first, from Steam, the EA app or your discs. For Linux and the Steam
Deck there is an experimental package; see
[OpenYR on Linux](https://github.com/mentalhomiega/OpenYR/blob/modern/docs/LINUX.md).

1. Download `OpenYR-beta<N>-Setup.exe` from our
   [releases page](https://github.com/mentalhomiega/OpenYR/releases). Take it only from there.
2. Run it. The setup is not signed, so Windows may show "Windows protected your PC". For the file
   from our releases page, choose More info, then Run anyway.
3. The setup looks for Yuri's Revenge in the registry, the default Steam, Origin and EA App folders
   and your Steam libraries. If it finds more than one copy, it asks which to use. If it finds none,
   install the game and press Search again, or press Browse and choose the folder that holds
   `ra2md.mix` and `ra2.mix`.
4. Choose where OpenYR goes. The default is `C:\Games\OpenYR`; an earlier install under
   `%LOCALAPPDATA%\Programs\OpenYR` is updated where it is. Program Files is refused. The setup
   needs no administrator rights.

It adds a Start Menu entry and, if you keep the box ticked, a desktop shortcut, and it lists OpenYR
under Apps & Features. Your Yuri's Revenge folder is not changed. Settings and saves are in the
`user` folder inside the OpenYR folder, and the settings file is `user\RA2MD.INI`.

If a required Yuri's Revenge file is missing when you start OpenYR, a window called "OpenYR game
files" lists what is missing and the places on this PC that hold your copy (Steam, the EA app, the
First Decade, discs, or a folder you choose). It copies from your own copy and never downloads game
files. The Start Menu has an entry for the same window. If the game itself reports that it cannot
start, press Game files in that message to open it.

### Updates and removal

The game offers a newer beta in a panel at the top right of the title menu. Press Update to install
it, or Later to hide the panel until you next start the game. An update keeps your settings and
saved game files. Some updates cannot load games saved by an older version; the panel then says
"Your saved games will not load in this version". Some updates are marked "(experimental)" because
they are still going through our full test run; press Later to stay on your build. To stop these
offers, add `OfferExperimental=no` under `[Update]` in `OPENTS.INI` in the OpenYR folder.
`Check=no` in the same section turns update checks off.

To remove OpenYR, use Apps & Features. The uninstaller keeps your settings and saves unless you
tick the box to delete them.

### If you cannot run the setup

Download `OpenYR-beta<N>.zip` from the same release. Extract its folder inside your Yuri's Revenge
folder, next to `gamemd.exe`, and start one of these:

- `Play.bat` opens the main menu.
- `Quick skirmish.bat` starts a skirmish against one computer player. Edit `user\SPAWN.INI` to change
  the map or the number of computer players.
- `Play mission.bat` starts any campaign mission; see
  [Missions from the zip](#missions-from-the-zip).

The zip gets no in-game updates. To move to a newer zip, extract it to its own folder, then copy the
`user` and `Mods` folders of the old one into it and let Windows replace the files. Do not extract a
new zip over an old folder: that replaces your settings with the defaults.

## Start playing

Start OpenYR from the Start Menu or the desktop shortcut.

- Campaign: Single Player > Campaign lists every mission. Pick one, set the difficulty and press
  Start.
- Skirmish: Single Player > Skirmish. Every player is a row. Press Add Computer for a computer player,
  then click its Status button to set its AI, difficulty and style. Game Options opens the options of the
  match, and Changed Options lists those that differ from the default.
- Other people: Multiplayer in the main menu; see [Multiplayer](#multiplayer).
- Mods: install and turn on a mod under Options > Mods, then restart. If a mod comes in parts,
  install the full download first, then each patch or music zip with Add files. You can also put a mod in
  `Mods\<name>\` inside the OpenYR folder. A `Mods` folder inside your Yuri's Revenge folder is
  searched too, and the OpenYR folder wins. OpenYR reads the keys that Ares and Phobos add
  for mods such as Mental Omega; they change nothing in the stock game.
- If OpenYR does not get to the main menu with mods on, start it again: it offers to start without
  them. Nothing is deleted.

### Settings you may want

Press Options in the main menu. The tabs are Game, Display, Graphics, Interface, Audio, Keyboard,
Accessibility, Performance and Mods.

- **Zoom:** use the mouse wheel. By default the map zooms out as far as the original game shows at
  2560x1440. Graphics > Extended zoom allows the 3840x2160 view. Debug mode lifts the limit in a
  single-player game.
- **Sidebar:** Graphics > Modern interface switches between the new sidebar and the original one.
- **Smooth movement:** Graphics > Motion smoothing draws extra pictures between game frames so units
  glide. Off draws one picture for each game frame, as the original does. Gameplay is the same.
- **4K screens:** on tall screens the sidebar, command bar and tooltips are drawn larger (2x at
  2160p). Display > UI scale changes it.
- **Keys:** Keyboard picks the Classic scheme (Yuri's Revenge's keys) or the Modern one, and rebinds
  any command.
- **Counters:** Game > Sidebar counters shows the power surplus and the harvesters at
  work beside the credits.
- **Replays:** turn on Record under Replays in the main menu to save every skirmish and network match
  you start, then play or delete them there. Campaign missions and loaded games are not recorded.
  While one plays, click or drag the timeline at the bottom to go to any moment, earlier or later.
  `-1 min`, `+1 min`, `+5 min` and `Go to` stand beside the match clock. The keys are Shift with the
  numeric keypad's minus or plus, Ctrl with plus, and Ctrl+G; the original interface has the keys only.
- **Saving:** Ctrl+F5 saves and Ctrl+F9 loads. A mission also saves itself when you complete an objective;
  Game > Objective saves turns that off.
- **Volume:** Audio has a Master volume slider and a Mute switch over all sound.
- **Color-blind modes:** Accessibility > Color-blind mode and Strength.
- **Speech priority:** Audio > Speech priority turns the effects down while EVA or a unit speaks.
- **Original game font:** Graphics > Original game font, on by default, draws text with the font of
  Yuri's Revenge even when a mod has its own. Turn it off for a mod whose font has letters the
  original lacks, such as a translation. It applies at the next start.
- **Other alphabets:** Graphics > Backup font, on by default, draws Chinese, Japanese, Korean,
  Cyrillic and Greek from a font on your computer instead of question marks. It applies at the next
  start.

## What changed in Beta 38

Every player in a match needs Beta 38. It does not play with 37.5. Saves from Beta 36.3 to 37.5 load.
Replays play only in the build that recorded them.

Computer players:

- Each computer player has an AI. Classic, the default, plays as the original does. Improved is the
  original with blind spots fixed. Tactician plans its own base, army and attacks.
- Improved defends against aircraft, picks its defenses by what its enemies own and keeps its factories
  busy.
- Tactician scouts, attacks with a gathered army, guards against engineers, takes oil derricks, uses
  heroes, spies, ships and superweapons, and moves to new ore.
- Tactician has a style: Balanced, Rusher, Defender or Raider. Random picks one in each match.
- No AI gets extra money, faster building or a view of the whole map.
- Computer players are named after their AI. Missions and co-op maps always play Classic.

Match room:

- Skirmish, LAN and online rooms share one screen with a row for each player.
- A window for each computer player sets its AI, difficulty and style, and Copy To All gives them to every
  computer player.
- Game Options opens a window with the options and a Defaults button. Changed Options lists what differs
  from the default, for guests too.
- An Accept counts only for the options it was given for.
- A LAN match starts with the last settings of the room, and a map goes to several guests at once.
- LAN rooms list every player when the names are long, and say who left and why.
- After a LAN match everybody is back in the same room with the same map, options, computer players and seats.

Watching and replays:

- The host of an online room can switch on Late Spectators, as on a LAN. Up to four people with the
  password can watch the running match, three minutes behind.
- A replay no longer stops once a minute to keep a state to go back to.
- The spectator's table shows how often each player moves the camera.
- Going back in a replay keeps the radar open.

Mods:

- The settings of the Phobos extension are supported, so mods that need Phobos can be tried. Phobos.dll itself
  is never loaded. In a report, name the mod and its version.

Missions:

- Maps can use the trigger actions, events and script lines of Phobos and the remaining trigger events
  of Ares. The mission pack Foehn Rising needs them.
- Mission packs: Add pack on the Custom tab of the mission list takes a pack's zip and does the rest.
  Dropping the zip on the game window works too. Several packs can be installed for one game, with a list
  to choose between them, and each pack changes only its own missions.
- A mission briefing opens in a window over the mission, with the objectives set apart.
- A theme plays while a mission loads.
- The free radar of a mission stays on while power is low.
- A superweapon keeps its aim when another one fires by itself.
- A mission loaded after a skirmish keeps its superweapons.
- A computer team gathers at the base of its own main enemy.

Speed:

- Large battles, and long searches for a way, take less work. The heaviest missions of Foehn Rising gain
  the most.
- A redraw of the whole view, as after a change of the map's light, takes about half as long.
- Automatic saves stop the game for less time.
- A command lost on the way holds up an online match for less time.
- Large mods start faster, and the map list opens quickly with many loose maps.

Units and structures, as in the original:

- Aircraft choose the weapon that suits their target. Mental Omega's Harriers no longer circle over
  soldiers and structures without firing.
- Fighters fire from the edge of their range, and a strafing run fires every shot.
- An aircraft finished without a free pad is refunded.
- Units that hover or teleport follow all their waypoints.
- A click with Shift held sets the rally point of several factories. Chrono Legionnaires warp to it.
- Rocketeers, Nighthawks, Chrono Legionnaires and Chrono Miners collect the crate they arrive on.
- Healed soldiers and repaired ships leave through the front.
- A shot that hits a ship shows its explosion. Only shots into open water splash.
- The units and structures of a player who surrenders are destroyed at once.
- Harvested ore fields grow back more slowly.
- Repairs at enemy depots no longer show on the radar, and income text stays hidden under the shroud.
- A paralyzed vehicle no longer blocks the war factory after an EMP.

Interface:

- The announcer waits 5 seconds before it repeats a line.
- The Keyboard page has Import and Export, and a Minimap right click switch that moves the view.
- The Interface page has Reset to defaults.
- Superweapon timers have a solid plate behind them.
- The color picker marks the colors other players have.
- A message says when the settings or keys cannot be saved. A damaged settings file is kept.
- Combat units first is switched off once for everybody who updates from Beta 37.4 or earlier. A
  selection box then selects all it holds. The switch is on the Debug tab.

Saves and freezes:

- A loaded game keeps its lights, colors, routes, trails, EM pulses and sidebar tab.
- A short stall no longer turns into a frozen game while its report is written.
- Fixed freezes on a busy computer during redraws and automatic saves.

Changes in earlier builds are in the [build history](https://github.com/mentalhomiega/OpenYR/blob/modern/docs/BUILD_HISTORY.md).

## What to try

Please try these first. They are new in Beta 38:

- Play a skirmish against each AI: Classic, Improved and Tactician. If a computer player stands still, runs
  out of money or attacks in an odd way, tell us its AI, difficulty and style.
- Set up a match in a skirmish, LAN or online room. Open the Game Options window and the window of a
  computer player, as host and as guest.
- Switch on Late Spectators in an online room and let somebody watch after the start. Tell us whether it
  connects and whether the players notice anything.
- Watch a replay to its end and move back and ahead on the timeline, also while it is paused. Does the match
  still look right after it?
- Play missions of Foehn Rising. Tell us about any objective, timer or reinforcement that does not come.
- Open Restate Briefing in missions of different campaigns. Is all of the text there?
- Load a save from an earlier beta, and save and load in the middle of a battle.

After these:

- Skirmish with several computer players, teams, start positions and colors.
- Play against a computer Yuri. Does it build up, attack and keep mining?
- Play campaign missions through. Tell us about any objective, timer, reinforcement or scripted event
  that comes at the wrong time or not at all.
- Complete an objective in a mission, lose it and load the last save from the Mission Failed window.
- Host a LAN or online match with teams and start positions, and open the Players window in it.
- Order several hundred units at once, and move the map along fences and walls.
- Harrier and Black Eagle attacks, landing after an airfield is destroyed, and ore unloading.
- Building and infantry animations that look stuck, flicker or play at the wrong time.
- Turn a mod on, restart, and check that it is still on and loaded.
- Loading screens at your normal resolution, and your own custom maps.
- To add a downloaded map, press Open Maps Folder on the Select Map screen, put the .yrm or .mpr
  file there, then open Skirmish or LAN again.
- The intro and campaign briefing movies. We decode them ourselves, so report stutter, lost sound or
  wrong colors.
- The sidebar with Graphics > Modern interface on and off.
- Mental Omega with Graphics > Original game font on and off, restarting in between. The `Game font:`
  line in the log names the archive the font came from.
- Zoom out with the wheel, then try Extended zoom.

## Multiplayer

Every player needs the same OpenYR build and the same mods. When two builds differ, the game says which
two they are and who has to update.

### Local network

Choose Multiplayer > Local network (LAN). A match seats up to 16 players, computer players included.
The host adds computer players with Add Computer, past the starts of the map as well. Choose Spectator
as your country to watch. If someone has joined but not pressed Accept, the host's Start reads Force
Start. A match needs two sides: Start stays off while everyone is on one team and there is no computer
player.

After a match everybody returns to the same room. A player who is done early waits there for the others,
who show as In match. Start stays off until everybody is back, and Remove opens the seat of a player who
is not coming. Everybody presses Accept again for the next match.

Up to four people can also watch a match that is already running, or more when the host switches on
Unlimited under Spectators.

- The host switches on Late Spectators in the room before the match starts. It is off in a new room and
  stays as it is after a match.
- To watch, open Local network (LAN), pick the running game in the Network games list and press Watch.
  You need the same OpenYR build and the same mods as the host.
- You see the match three minutes behind the players and cannot give orders. If it has run for less
  than that, a box counts down to the start.
- The host sees who watches in the Players window of the pause menu and can remove them there. A
  removed person cannot watch that match again.
- The players must not notice you. Tell us if their match stutters when somebody starts to watch, or
  if what you see differs from what they played.

### Built-in CnCNet lobby (experimental)

OpenYR has its own CnCNet lobby, so you do not need the CnCNet client. The CnCNet admins allow us to
test it. Our games show as normal Yuri's Revenge games in the CnCNet lists.

1. In the main menu, choose Multiplayer, then Online lobby. The first connection takes a few seconds.
   Your name is at the top. Type another and press Enter to change it.
2. To host, type a password, which the lobby requires for now, press Host Game and choose a map. Tell
   your friends your nickname and the password. Press Start when everyone has accepted. It stays off
   while everyone is on one team and there is no computer player.
3. To join, type the password, pick the host's game and press Join. A new game can
   take up to 30 seconds to show in the list. Set your country, color, team and start position, and
   press Accept.
4. Everyone must run the same OpenYR build. Stock Yuri's Revenge players cannot play in these games,
   so only join games from people you know are on OpenYR.
5. If someone joins who doesn't know about OpenYR, the host must tell them this is an OpenYR test
   game. The game also posts a notice when someone joins, and a stock player who joins is removed
   after 20 seconds.
6. Connect only once from each PC. Don't run two copies at the same time. CnCNet's chat server bans
   an internet address that makes too many connections.

A running match can be watched here too, when the host has switched on Late Spectators in the room. The
game then stays in the list. Type the password, pick the game and press Watch. The delay and the limit
of four are those of a local network, and the host's Players window can remove a spectator. This is new
and we have tested it on one PC only, so tell us whether it connects, how long it takes and whether the
players notice anything.

The lobby and the room both have chat. Double-click a name in the lobby for a private message. A room
seats up to 16 players.

### CnCNet client

The CnCNet admins have agreed to our testers trying OpenYR through the CnCNet client. Only do this
with other testers, everyone on the same OpenYR build. Rooms of the client take 8 players.

1. In the main menu, choose Multiplayer, then CnCNet client. The page finds your CnCNet Yuri's
   Revenge install. If it cannot, choose Choose folder... and pick the folder that holds
   `CnCNetYRLauncher.exe`.
2. Choose Create copy. The page lists every change first, then makes a new folder beside your
   install, named with ` - OpenYR` added. If it cannot write there, the copy goes to the
   `OpenYR CnCNet` folder in `Games` on your Windows drive. Change destination... picks another
   folder. Your install is not changed.
3. Choose Start CnCNet. It starts the CnCNet client from the new folder, and this game closes.
4. Players on the same home network can use a LAN lobby. Players in different places use a custom
   online lobby with a password. Never use ranked games or Quick Match with this build.
5. In the lobby, leave these off: Red Alert 2, Lock Game Speed and Crates Appear. Super weapons can
   stay on All. Set AI Modifier to Vanilla or Brutal. Choose a Battle, Megawealth, Meat Grinder or
   Naval War game, on a map from the Battle list. Do not use Free For All, Cooperative, Unholy
   Alliance, Team Alliance, Blitz, Mod Maps, ladder, Survival or Land Rush games, or Extreme AI or
   Nightmare AI. The [CnCNet page](https://github.com/mentalhomiega/OpenYR/blob/modern/docs/CNCNET_TESTING.md#game-modes) says why for each mode.
6. In a match, press Enter for a message to everyone or Backspace for your allies, type it, and press
   Enter to send.

Without the CnCNet client page, double-click `CnCNet setup.bat` in the OpenYR folder and choose 1. It
makes the same copy, asks before changing anything, and prints every file it changes.

If the client updates and the game stops starting OpenYR, open the CnCNet client page. If it says the
client edits are missing, choose Repair copy. Without the page, check that the copy's
`Resources\ClientDefinitions.ini` still has `GameExecutableNames=OpenYRGame.exe`, and run
`CnCNet setup.bat` again with a new folder if it does not.

To remove the copy, choose Remove OpenYR copy on the page and confirm, or run `CnCNet setup.bat` and
choose 2. Either deletes only that folder.

We have only tested the client with an early build. If it refuses to start the game or warns about
modified files, tell us what it says.

After any multiplayer match, desync or not, every player should send the `Debug` folder beside
`OpenYRGame.exe`, with the time, the map and the number of computer players.

## Debug mode

Debug mode has cheats for reaching the part you want to test. Turn it on under Options > Game >
Debug mode. It works in campaign missions and skirmish, never in network games. You can change the
keys under Options > Keyboard, in the Debug group.

| Key | Cheat |
|---|---|
| Ctrl+Shift+I | Infinite money (on/off) |
| Ctrl+Shift+U | Unlock everything your side can build (on/off) |
| Ctrl+Shift+B | Instant build (on/off) |
| Ctrl+Shift+V | Reveal the map (on/off) |
| Ctrl+Shift+O | Full power (on/off) |
| Ctrl+Shift+G | Your units and buildings take no damage (on/off) |
| Ctrl+Shift+K | Charge all your superweapons now |
| Ctrl+Shift+W | Win the mission now (a campaign continues to the next mission) |
| Ctrl+Shift+L | Lose the mission now |
| Ctrl+Shift+F | Run as fast as your computer allows (on/off) |
| Ctrl+Shift+H | Heal the selected units and buildings |
| Ctrl+Shift+E | Promote the selected units by one rank |
| Ctrl+Shift+D | Destroy the selected units and buildings |
| Ctrl+Shift+C | Open the debug console |

When you report a problem from a game where you used a cheat, say which ones. The game's log records
each cheat used.

## Missions from the zip

`Play mission.bat` comes with the zip, not the setup. Keep it in the same folder as
`OpenYRGame.exe`. Double-click it, type the mission (`A1` to `A7` for Allied, `S1` to `S7` for
Soviet) and press Enter, then type the difficulty (0 easy, 1 normal, 2 hard) or press Enter for
normal. From a command prompt in the folder, `"Play mission.bat" S3 2` does the same.

It keeps its own settings and saves in a `mission` folder. It copies the settings from
`user\RA2MD.INI` each time, so a change made during a mission is lost at the next launch. To change
settings for missions, start `Play.bat`, set them in Options and close the game, or edit
`user\RA2MD.INI` in Notepad:

```
[Video]
ScreenWidth=1920
ScreenHeight=1080
```

## Reporting a problem

With the modern menus, press Escape in the game and choose Report Problem. The result screen after a
match has the same button. The classic menus have neither button. In both, the game opens the same
window by itself after a crash, freeze or out-of-sync match. Type what went wrong, then:

- Send uploads the zip to us, and the window says whether it arrived. The game can go on meanwhile. If
  our server does not answer, the zip goes through Cloudflare to a private channel of our Discord.
- Copy copies the zip. In our Discord, click the message box of `#bug-reports` and press Ctrl+V.
- Open Folder shows the zip in the `Reports` folder.
- Close sends nothing.

A report that could not be sent is kept, and the next game start tries again. The window lists the
files. The logs hold player nicknames and details of your PC, such as its Windows version, processor
and graphics card. Crash dumps and logs can also hold chat text and folder names. Set
`ReportUpload=never` under `[Options]` in `user\RA2MD.INI` if you never want to be asked.

When a match goes out of sync, we need the file from every player.

With each problem, tell us:

- what you did, step by step, and the map or mission;
- what you expected and what happened;
- the version text at the bottom left of the title menu, such as `Beta 38 (a1b2c3d, x64)`.

Attach a screenshot if you can, and the zip from Report Problem. Without the zip, attach the newest
file in the `Debug` folder next to `OpenYRGame.exe`, and after a crash the newest folder in
`Exceptions` beside it.

## Report form

Copy the first part once, and the problem part once for each problem.

### Your details

- Name:
- Build (from the top of this page):
- Windows version:
- Graphics card:
- Screen resolution and game resolution:
- Full screen or windowed:
- Motion smoothing setting:
- Mods turned on:

### Problem

- Title (one line):
- Type (crash, freeze, wrong behavior, looks wrong, missing feature or suggestion):
- Where (menu name, campaign mission, or skirmish map and number of players):
- Steps to make it happen:
  1.
  2.
  3.
- What you expected:
- What happened:
- How often (every time, sometimes or once):
- Screenshot or video:
- Log or crash folder attached (yes or no):

### General feedback

- What worked well:
- What felt wrong or different from the original:
- What you would most like next:

## Known issues

These are the known issues of Beta 38.

Not finished:

- Watching an online match has run on one PC only, never over the real CnCNet servers.
- Tactician does not send its army in transports, and does not settle or take structures on other islands.
- Most of Yuri's Revenge's rules are read, but not every setting. If a unit, weapon or superweapon
  behaves differently from the original, tell us its name and what it should do.
- The classic menus are hidden until we rework them.
- Start positions on a random map are not numbered in the lobby.

Mental Omega:

- Our test scripts win the missions of Foehn Rising with units that cannot be destroyed. We have not
  played them all by hand.
- Online matches with a Foehn player went out of sync in Beta 37. We fixed the causes we found, but
  have not played one online since. If a match goes out of sync, send us the report from every player.
- Co-op Attack on Buggy can stop moving forward in about one match in twenty, more often on Mental.
  The map's own timers cause it. The mission goes on by itself after 50 minutes of game time.
- Co-op missions need two people. They cannot be won with a computer partner, as in Mental Omega itself.
- Epsilon 22: Unthinkable [ETOTAL] is harder since Beta 37.1, because all of the enemy's landings now
  arrive.

Other problems:

- A piece of cliff can vanish for a moment and then draw again. If it still happens, send a screenshot
  with the map name.
- After Send, the window may say that the report could not be sent. Press Copy there and paste the zip
  in our Discord instead.
- Saves older than Beta 36.3 do not load.
- A 32-bit OpenYR (Beta 34.1 and earlier) cannot join a game with this build, and its replays do not
  play.
