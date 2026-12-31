# OpenYR play-test notes

Beta 37.4 (experimental), 30 December 2026

OpenYR is an open-source rebuild of the Red Alert 2: Yuri's Revenge engine. It plays Yuri's Revenge
with a higher frame rate, map zoom, new menus and larger matches. It contains no game files, so you
need your own copy of Yuri's Revenge.

This is a test build, so expect bugs. Please report anything that breaks, looks wrong or behaves
differently from the original game.
[Reporting a problem](#reporting-a-problem) says what to send.

- [Install](#install)
- [Start playing](#start-playing)
- [What to try](#what-to-try)
- [Known issues](#known-issues)
- [Reporting a problem](#reporting-a-problem)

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
  then set its difficulty and its AI: Classic plays as the original does, Improved is the original with
  its blind spots fixed, and Tactician plans its own base, army and attacks.
- Other people: Multiplayer in the main menu; see [Multiplayer](#multiplayer).
- Mods: install and turn on a mod under Options > Mods, then restart. If a mod comes in parts,
  install the full download first, then each patch or music zip with Add files. You can also put a mod in
  `Mods\<name>\` inside the OpenYR folder. A `Mods` folder inside your Yuri's Revenge folder is
  searched too, and the OpenYR folder wins. OpenYR reads many of the keys that Ares and Phobos add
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

## What to try

- Skirmish with several computer players, teams, start positions and colors. Does an open drop-down
  list draw over the rows below it?
- Play against each computer AI, and against several at once. Say which AI and difficulty it was when a
  computer player stands still, runs out of money or attacks in an odd way.
- Play against a computer Yuri. Does it build up, attack and keep mining?
- Play campaign missions through. Tell us about any objective, timer, reinforcement or scripted event
  that comes at the wrong time or not at all.
- Complete an objective in a mission, lose it and load the last save from the Mission Failed window.
- Host a LAN or online match with teams and start positions, and open the Players window in it.
- Open the drop-down lists in a room with the mouse, above all a mod's own options.
- Switch on Late Spectators in a LAN or CnCNet room and let somebody join to watch after the start.
- Order several hundred units at once, and move the map along fences and walls.
- Harrier and Black Eagle attacks, landing after an airfield is destroyed, and ore unloading.
- Building and infantry animations that look stuck, flicker or play at the wrong time.
- Turn a mod on, restart, and check that it is still on and loaded.
- Loading screens at your normal resolution, and your own custom maps.
- To add a downloaded map, press Open Maps Folder on the Select Map screen, put the .yrm or .mpr
  file there, then open Skirmish or LAN again.
- Go back and ahead in a replay on the timeline, also while it is paused and after it has ended. Does the
  match still look right after it?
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
The host adds computer players with Add Computer, past the starts of the map as well. Choose Spectator as your country to
watch. If someone has joined but not pressed Accept, the host's Start reads Force Start. A match
needs two sides: Start stays off while everyone is on one team and there is no computer player.

Up to four people can also watch a match that is already running, or more when the host switches on
Unlimited under Spectators.

- The host switches on Late Spectators in the room before the match starts. It is off each time a room opens.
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
2. To host, type a password, which the lobby requires for now, press Host Game and choose a map. Tell your friends your
   nickname and the password. Press Start when everyone has accepted. It stays off while everyone
   is on one team and there is no computer player.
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

The lobby and the room both have chat. Double-click a name in the lobby for a private message. A room seats
up to 16 players.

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

## Known issues

These are the known issues of Beta 37.4.

Not finished:

- Most of Yuri's Revenge's rules are read, but not every setting. If a unit, weapon or superweapon
  behaves differently from the original, tell us its name and what it should do.
- The classic menus are hidden until we rework them.
- Start positions on a random map are not numbered in the lobby.

Mental Omega:

- Online matches with a Foehn player went out of sync in Beta 37. We fixed the causes we found, but
  have not played one online since. If a match goes out of sync, send us the report from every player.
- Some missions are not confirmed winnable: Soviet 23: Fatal Impact [SFATAL], Allied 05: Bad Apple
  [ABADAPPLE], Epsilon 13: The Conqueror [EDILEMMA] and the Special Op Obstinate [AOBST].
- Some missions of the pack Foehn Rising cannot be finished yet. A later build brings the
  trigger actions they need.
- Co-op Attack on Buggy can stop moving forward in about one match in twenty, more often on Mental.
  The map's own timers cause it, in the original too. Restart the mission.
- Co-op missions need two people. They cannot be won with a computer partner, as in Mental Omega itself.
- We have not seen two players win co-op Blut Royale on Normal in our own tests.
- Epsilon 22: Unthinkable [ETOTAL] is harder than before, because all of the enemy's landings now arrive.

Other problems:

- A piece of cliff can vanish for a moment and then draw again. If it still happens, send a screenshot
  with the map name.
- After Send, the window may say that the report could not be sent. Press Copy there and paste the zip
  in our Discord instead.
- Saves from Beta 36.3 to 37.3 load. Older saves do not.
- A 32-bit OpenYR (Beta 34.1 and earlier) cannot join a game with this build, and its replays do not
  play.

## Reporting a problem

With the modern menus, press Escape in the game and choose Report Problem. The result screen after a
match has the same button. The classic menus have neither button. In both, the game opens the same window by itself after a crash, freeze or out-of-sync match. Type what
went wrong, then:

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
- the version text at the bottom left of the title menu, such as `Beta 37.4 (a1b2c3d, x64)`.

Attach a screenshot if you can, and the zip from Report Problem. Without the zip, attach the newest
file in the `Debug` folder next to `OpenYRGame.exe`, and after a crash the newest folder in
`Exceptions` beside it.

## What changed in Beta 37.4

A hotfix. Every player in a match needs 37.4; it does not play with 37.3. Replays play only in the build
that recorded them.

Missions:

- Campaign computer players build on past a structure that finds no place.
- Missions allow building next to an ally's construction yard, as the original does.
- Maps that name a country of their own start its houses, teams and triggers.
- Reinforcements come out of a structure on the cell the map gives.
- In Mental Omega missions, a superweapon whose structure is switched off waits until it is switched on.

Freezes and crashes:

- Fixed freezes when a transport with a Cyclops Walker inside is destroyed, and at the end of a full
  tunnel.
- Fixed crashes with a vehicle turned back at a tunnel, an empty INI file, and mission packs that hold a
  map without a `[Basic]` section.
- Fixed false freeze reports from closing the game and from the Windows file window.

Units and weapons:

- Player units no longer open fire by themselves on buildings that pose no threat.
- Select Combatants (P) picks the units the original picks. It left out attack dogs, Crazy Ivans and Terror
  Drones, and Mental Omega's Duplicants, Bloaticks and Deviatresses.
- Holding Ctrl and Shift no longer blocks the waypoint key, so attack-moves can be planned.
- Soldiers in a Bio Reactor come out when it is destroyed.
- A homing missile keeps its height until it is close to a Kirov or another flying target.
- A hovering vehicle hit by an EMP in the war factory's door no longer blocks it.
- Mental Omega: a Robot Tank that comes back from water to land no longer runs out of shots for good.
- Mental Omega: Shrikes, Dybbuks and the Kingsnake's drone fight aircraft, soldiers leave a sold or
  destroyed Medic Bunker, the Huntress boards transports, and Chrono Legionnaires earn experience once
  for each kill.

Graphics:

- Many sonic waves, magnetic beams and shockwaves at once, and range rings, no longer slow the game down.
- The graphics card draws the map in the classic interface too. Large battles run several times faster
  there, at about the speed of the modern interface.
- The classic interface no longer flickers while it zooms.
- Strong explosions shake the map again, not only the interface.
- Mental Omega's shells have their own colors, and messages have the color of their player.
- Fixed glows left behind by the Chronolift, cut-off sinking cruisers, the nuclear missile's jump at
  launch and the outline of the emblem on the score screen.

Menus and multiplayer:

- The mission list opens much faster with a large mission pack.
- The Mods page knows the mission pack Foehn Rising. The known issues list what does not work yet.
- A match no longer refuses players who installed the same mod with different OpenYR builds.
- A LAN match waits until every player has the latest options before it starts.
- When online players do not run the same game, all of them are told what differs.
- Crash and freeze reports hold the log of the match they are about.

Changes in earlier builds are in the [build history](https://github.com/mentalhomiega/OpenYR/blob/modern/docs/BUILD_HISTORY.md).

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
