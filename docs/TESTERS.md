# OpenYR play-test notes

Beta 37, 19 December 2026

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

The zip gets no in-game updates.

## Start playing

Start OpenYR from the Start Menu or the desktop shortcut.

- Campaign: Single Player > New Campaign lists every mission. Pick one, set the difficulty and press
  Play.
- Skirmish: Single Player > Skirmish.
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
- **Counters:** Game > Power and harvester counters shows the power surplus and the harvesters at
  work beside the credits.
- **Replays:** Game > Record replays saves every skirmish you start. Play or delete them from Replays
  in the main menu. Campaign missions and loaded games are not recorded.
- **Colour-blind modes:** Accessibility > Colour-blind mode and Strength.
- **Speech priority:** Audio > Speech priority turns the effects down while EVA or a unit speaks.
- **Original game font:** Graphics > Original game font, on by default, draws text with the font of
  Yuri's Revenge even when a mod has its own. Turn it off for a mod whose font has letters the
  original lacks, such as a translation. It applies at the next start.
- **Other alphabets:** Graphics > Glyph fallback, on by default, draws Chinese, Japanese, Korean,
  Cyrillic and Greek from a font on your computer instead of question marks. It applies at the next
  start.

## What to try

- Skirmish with several computer players, teams, start positions and colours. Does an open drop-down
  list draw over the rows below it?
- Play against a computer Yuri. Does it build up, attack and keep mining?
- Play campaign missions through. Tell us about any objective, timer, reinforcement or scripted event
  that comes at the wrong time or not at all.
- Harrier and Black Eagle attacks, landing after an airfield is destroyed, and ore unloading.
- Building and infantry animations that look stuck, flicker or play at the wrong time.
- Turn a mod on, restart, and check that it is still on and loaded.
- Loading screens at your normal resolution, and your own custom maps.
- The intro and campaign briefing movies. We decode them ourselves, so report stutter, lost sound or
  wrong colours.
- The sidebar with Graphics > Modern interface on and off.
- Mental Omega with Graphics > Original game font on and off, restarting in between. The `Game font:`
  line in the log names the archive the font came from.
- Zoom out with the wheel, then try Extended zoom.

## Multiplayer

Every player needs the same OpenYR build and the same mods. When two builds differ, the game says which
two they are and who has to update.

### Local network

Choose Multiplayer > Local network (LAN). A match seats up to 16 players, computer players included.
The host adds and removes seats with Add Seat and Remove Seat. Choose Spectator as your side to
watch. If someone has joined but not pressed Accept, the host's Go! reads Force start.

### Built-in CnCNet lobby (experimental)

OpenYR has its own CnCNet lobby, so you do not need the CnCNet client. The CnCNet admins allow us to
test it. Our games show as normal Yuri's Revenge games in the CnCNet lists.

1. In the main menu, choose Multiplayer, then Online lobby. The first connection takes a few seconds.
   Your name is at the top. Type another and press Enter to change it.
2. To host, type a password if you want one, press Host game and choose a map. Tell your friends your
   nickname and the password. Press Go! when everyone has accepted.
3. To join, type the password if there is one, pick the host's game and press Join. A new game can
   take up to 30 seconds to show in the list. Set your side, colour, team and start position, and
   press Accept.
4. Everyone must run the same OpenYR build. Stock Yuri's Revenge players cannot play in these games,
   so only join games from people you know are on OpenYR.
5. If someone joins who doesn't know about OpenYR, the host must tell them this is an OpenYR test
   game. The game also posts a notice when someone joins, and a stock player who joins is removed
   after 20 seconds.
6. Connect only once from each PC. Don't run two copies at the same time. CnCNet's chat server bans
   an internet address that makes too many connections.

The game list has no chat; the room has. A room seats up to 16 players.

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

These are the known issues of Beta 37.

Not finished:

- Most of Yuri's Revenge's rules are read, but not every setting. If a unit, weapon or superweapon
  behaves differently from the original, tell us its name and what it should do.
- The classic menus are hidden until we rework them.
- Start positions on a random map are not numbered in the lobby.

Mental Omega:

- A Mental Omega match can still go out of sync. If it does, send us the report file from every
  player.
- Some missions are not confirmed winnable: Allied Hamartia [AHAMARTIA], Soviet 23: Fatal Impact
  [SFATAL] and some of the late Epsilon and Foehn missions.

Other problems:

- A soldier sometimes plays its walk animation without moving, which can also stop it deploying. A
  replay, or the map and what you did just before, helps.
- A piece of cliff can vanish for a moment and then draw again. We have not reproduced it; send a
  screenshot with the map name.
- After Send, the title menu may say that your report could not be sent. Post the file from the folder
  it names in our Discord instead.
- Saves from earlier builds usually do not load. Start a new game with each new build.
- A 32-bit OpenYR (Beta 34.1 and earlier) cannot join a game with this build, and its replays do not
  play.

## Reporting a problem

Press Escape in the game and choose Report Problem. The result screen after a match has the same
button. It puts the logs in one zip and copies it. In our Discord, click the message box of
`#bug-reports`, press Ctrl+V and say what went wrong. The zip is also kept in the `Reports` folder.
Report Problem sends nothing by itself.

After a crash, freeze or out-of-sync match, the game asks what to do with its report. Send uploads it
to our server, and the title menu then says whether it arrived. Copy for Discord copies the zip for
you to paste, and Don't send drops it. The logs hold player nicknames and details of your PC, such as its Windows version, processor and graphics
card. Crash dumps and logs can also hold chat text and folder names. Set `ReportUpload=never` under
`[Options]` in `user\RA2MD.INI` if you never want to be asked.

When a match goes out of sync, we need the file from every player.

With each problem, tell us:

- what you did, step by step, and the map or mission;
- what you expected and what happened;
- the version text at the bottom left of the title menu, such as `Beta 37 (a1b2c3d, x64)`.

Attach a screenshot if you can, and the zip from Report Problem. Without the zip, attach the newest
file in the `Debug` folder next to `OpenYRGame.exe`, and after a crash the newest folder in
`Exceptions` beside it.

## What changed in Beta 37

Every player in a match needs 37; it does not play with 36.x.

- Skirmish takes up to 16 players. Add Seat and Remove Seat add or remove players past the ones the
  map was made for. Extra players start on open ground, as far from the others as possible. On a
  small map some may not fit, and a message says who sits out.
- LAN games take up to 16 players, people and computer players mixed. The host's lobby has Add Seat
  and Remove Seat, and a note says how many players start on open ground. A mod or map that sets a
  lower player limit keeps it.
- Rooms made in the game's own CnCNet lobby take up to 16 too. A ninth person can join only while
  everyone in the room is on the host's build. The CnCNet client's own rooms still take 8.
- The random map screen offers 2 to 16 players. A map for 9 to 16 players is larger, so each player
  has the room an 8-player map gives, and it has that many numbered starts. Maps for 2 to 8 players
  are unchanged.
- A random snow map with Cities above 0 no longer freezes the game.
- You can watch a match: choose Spectator as your side in the skirmish screen, the LAN lobby or the
  CnCNet room. A spectator takes no start, colour or team and does not use up a seat. The whole map is
  visible, and a match needs two sides that can fight; the start note says when it has only one. The
  result screen and the match menu list spectators apart from the players. A room's host turns
  spectators off with `/spectators off`.
- When everyone has joined but some players have not pressed Accept, the host's Go! reads Force
  start in the CnCNet room and the LAN lobby. It asks first, naming who is not ready, and starts them
  with the side, colour, start and team they have now. It stays off, with the reason beside it, while
  a player lacks the map or files, is on another build or is still joining. Auto-start still waits for
  everyone.
- The Mods page lists mods as a tree. Yuri's Revenge and each total conversion (Mental Omega, say)
  have a round button, and one is chosen at a time. Submods (the Gedo Edition) and mission packs sit
  under their game, and turning one on chooses its game. Mission packs of one game can be on together.
- Browse has a Type selector and names each mod's kind. A list that breaks these rules is shown as it
  is, with a note on the row, until you change something.
- A won mission has a star: bronze for Easy, silver for Normal and gold for Hard, with the
  difficulty's name at the end of the row. Winning it again on an easier difficulty keeps the better
  star. Missions you won in an earlier build have an outlined star and read "Won".
- The mission list has a Campaign and a Custom side. Custom lists the missions of every mission pack
  that is on, under headings with the pack's name. Two packs can use the same map file names.
- The main menu has a Statistics page, for this PC only. It shows games, wins and time for skirmish,
  LAN and online games and campaign missions, your favourite country, your best score, what you
  destroyed and lost, and your last ten matches. A mod has its own figures. A match counts when it
  finishes or when you leave it after two minutes; spectating, replays and matches that go out of
  sync do not count. Reset asks first. The figures are in `Statistics.ini` in your user folder and are
  never sent anywhere.
- There is a new setup program in the style of the game, which also repairs and removes OpenYR.
- Mods are installed on the Mods page of Options, from a folder or a zip. The launcher no longer asks
  which mod to play.
- The Mods page has a Browse mods... view with a search box, listing mods from our own list. Get opens
  the mod's page in your browser. When the download finishes, the game finds it in your Downloads
  folder and asks before installing it. It never installs, opens or deletes anything by itself. A .7z
  or .rar file has to be unpacked first, then installed with Install from folder. Installers (.exe)
  are never run.
- The classic menus are hidden until we rework them.
- Ctrl+Shift+C opens a debug console in single-player games, with money, build, damage, super weapon,
  unit and computer player tools.
- Naval transports no longer lead a landing team, as in the original game.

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
- Type (crash, freeze, wrong behaviour, looks wrong, missing feature or suggestion):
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
