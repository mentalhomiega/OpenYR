# Build history

What changed in each play-test build before Beta 38, newest first. Current notes are in
[TESTERS.md](TESTERS.md). An entry describes its own build, and later builds may have changed it.

## New in Beta 37.5

A hotfix. Every player in a match needs 37.5; it does not play with 37.4. Replays play only in the build
that recorded them.

The battle behind the title menu no longer reaches into a real game:

- Games started from the menus kept the view of the battle's spectator. Cloaked enemies showed as shadows,
  enemy units showed their marks under the pointer, and the radar worked without a radar structure. Loading
  a save from such a game corrects it.
- A LAN match could go out of sync at its start when Rocketeers were flying in the battle. The same fault
  changed how a skirmish played out.
- The skirmish screen could open with the game speed, short game, redeploy and superweapon options of the
  battle's map. The credits limit could come from that map too.
- Order lines stay on screen for their usual moment at the start of a game.
- A zoom or screen effect that a mission had set ends with the mission.

Units and structures:

- A selection box and Select View select everything they hold, as in the original. Engineers, miners and
  MCVs were left out when combat units were in the box. The setting Combat units first on the Debug tab
  brings that back. It is off after the update, also for players who had it on.
- Holding T and clicking a unit or structure selects all of its type.
- Garrisoned soldiers stay inside when the side that owns them changes. Allied 05: Bad Apple needs this.
- Structures that a superweapon delivers build up first, as in Mental Omega.
- Smoke and other particles have their right colors.
- The modern radar no longer leaves out a structure in sight.
- Closing the Keyboard page of the settings no longer leaves the game open to a crash.

## New in Beta 37.4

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

## New in Beta 37.3

Every player in a match needs 37.3; it does not play with 37.2. Replays play only in the build that
recorded them.

Multiplayer and lobbies:

- The drop-down lists of a mod's game options open with the mouse. Before, a click set the first or
  second choice, such as a game speed of 5 or 6.
- A LAN match on a map that is a separate file starts for every player.
- Others on the network can watch a LAN match that is already running, three minutes behind.
- Skirmish, LAN and online rooms offer the stock game modes, such as Free For All, Megawealth and
  Naval War.
- Skirmish has a Harvester Truce switch.
- A color shows as a stripe on its button, and computer players have names that tell them apart.
- The LAN game list shows each game's mods. A player whose game is gone leaves the room, and you can
  host again after a match.
- A match cannot start with everyone on one team.
- A beaten player sees that they are out and watching. Computer players fight on when only spectators
  are left.

Replays:

- A timeline at the bottom goes to any moment, earlier or later.
- A replay shows the whole map from the start.

Graphics and speed:

- Explosions and smoke on a building are drawn whole, without boxes or cut edges. Graphics > Whole
  effects on buildings turns this off.
- Thin fences no longer flicker while the map moves.
- The pause after an order to a very large group is much shorter, and very large selections and
  pulsing buildings cost less to draw.
- The player's screenshot key saves the map instead of a magenta or black picture.

Gameplay:

- Infantry scatter without a delay.
- Fixed Chrono Miners waiting before they unload, aircraft that ignored orders after leaving a pad,
  units that dropped their next order and trains that could put a match out of sync.
- A computer Yuri no longer builds Slave Miners without end, and computer players build at the
  original's pace.
- Fixed crashes with teleporting soldiers and with searchlight towers that change owner.
- Fixed Mental Omega teams, EMP effects, superweapon rules and co-op partners that stopped missions.

Menus and sound:

- The arrow keys walk the menus, Escape goes back one menu, and the pause menu lists the keys.
- A build button's tooltip shows the build time and what a dark button waits for.
- Accessibility > Announcer text writes what the announcer says. The in-game messages are larger on
  screens up to 1920x1080.
- The window's close button closes the game.
- The Mods page fills the window, and the map list opens at once.

## New in Beta 37.2

Every player in a match needs 37.2; it does not play with 37.1. Replays play only in the build that
recorded them.

Missions:

- A mission saves itself when an objective is completed, under the objective's name.
- After a loss, load the last save, restart, or change the difficulty first.
- The mission score is a window with Replay Mission and Main Menu.
- Quick Save is on Ctrl+F5 and Quick Load on Ctrl+F9. Save names give the side and mission number.
- The game no longer crashes when an airfield is destroyed under a team's aircraft.
- Fixed Mental Omega missions where Libra died early, support powers disappeared, triggers repeated or
  a prisoner joined too soon, among them Allied Hamartia.

Multiplayer:

- LAN rooms have teams and start positions, and the pins on the map can be clicked.
- Online rooms can play a mod's co-op and challenge maps.
- LAN and online matches save themselves. After an out-of-sync match the host can load a save made
  before it.
- A Players window lists everyone in a match and offers alliances.
- Rooms start with Short Game, Re-Deployable MCV and alliances on, and have Superweapons and Build Off
  Ally switches.
- The game lists say why they show no games.

Menus and sound:

- The result window after a skirmish or online match answers the mouse and keyboard again.
- Audio has a Master Volume and a Mute switch.
- Report Problem is one window, also after a crash or an out-of-sync match, and says whether the report
  arrived.
- The title screen shows the mods in force.
- Every button that starts a game reads Start. New Campaign is now Campaign.
- The replay list has a Record switch, and the map screen an Open Maps Folder button.
- Some settings moved to the page where they belong.

Other changes:

- A replay can no longer open files outside the game's folders.
- Random maps keep rocks away from start points.
- Looping sounds of animations return after a load.

## New in Beta 37.1

Every player in a match needs 37.1; it does not play with 37.

Multiplayer:

- Fixed several causes of out-of-sync matches, among them a skirmish or mission played before a LAN
  match, and Mental Omega matches with Foehn.
- Long matches, matches of more than eight players and matches on a poor connection no longer lose
  orders.
- Network matches are recorded as replays.
- Spectators and replay watchers have an interface of their own, with production and support powers.
- The online lobby shows the player's name and lets it be changed, and private chats open from their tab.
- LAN lobbies take more than two people again, and say when a player cannot get the map.
- A player who fails to load no longer takes the others out of the match.

Missions:

- Campaign lists all 14 Yuri's Revenge missions, and the Red Alert 2 missions with their own rules.
- Epsilon 1: Peacekeeper can be completed.
- Fixed bridges, transports, reinforcements and triggers that stopped or stalled missions.
- Mental Omega has quick saves and automatic saves of its own.

Units and structures:

- Vehicles no longer jump back after a Chronosphere or a Magnetron moved them.
- Damage to some bridge piers no longer freezes the game.
- Hovering vehicles are repaired at a naval yard instead of sinking.
- Soldiers stop walking on the spot.
- Dogs and other melee units keep up with their target.
- Base defenders do not chase what they cannot shoot.
- Transports go on unloading when room appears, and wait for soldiers on their way.
- Every player hears an Ivan bomb tick.
- Miners, Slave Miners, Tank Bunkers and Siege Choppers follow orders as in the original.

Computer players:

- They send parked aircraft out in teams, replace lost miners and use their repair depots after a load.
- A production limit or a lost naval yard no longer stops their attacks.

Mental Omega:

- More weapons, support powers and structures work as in the original mod.
- Broken art, sounds, movies and maps no longer crash the game.

Interface and sound:

- Announcer lines for alliances, Robot Tanks, repairs and the power countdown play as in the original.
- Radar transmissions play again, and the sound comes back after them.
- Buttons in message boxes are evenly spaced, and long names and messages fit.
- The picture returns after the graphics driver restarts.

Other changes:

- Zooming, large vehicle battles and long games take less time to draw.
- The same random map number makes a different map than in Beta 37.
- An interrupted setup or mod install no longer leaves a broken copy behind.
- The game starts under Wine and Proton on Linux. We have tried this only in a virtual Linux, not on a
  real Linux PC.

## New in Beta 37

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
- Matches can be watched: choose Spectator as the side in the skirmish screen, the LAN lobby or the
  CnCNet room. A spectator takes no start, color or team and does not use up a seat. The whole map is
  visible, and a match needs two sides that can fight; the start note says when it has only one. The
  result screen and the match menu list spectators apart from the players. A room's host turns
  spectators off with `/spectators off`.
- When everyone has joined but some players have not pressed Accept, the host's Go! reads Force
  start in the CnCNet room and the LAN lobby. It asks first, naming who is not ready, and starts them
  with the side, color, start and team they have now. It stays off, with the reason beside it, while
  a player lacks the map or files, is on another build or is still joining. Auto-start still waits for
  everyone.
- The Mods page lists mods as a tree. Yuri's Revenge and each total conversion (Mental Omega, say)
  have a round button, and one is chosen at a time. Submods (the Gedo Edition) and mission packs sit
  under their game, and turning one on chooses its game. Mission packs of one game can be on together.
- Browse has a Type selector and names each mod's kind. A list that breaks these rules is shown as it
  is, with a note on the row, until something is changed.
- A won mission has a star: bronze for Easy, silver for Normal and gold for Hard, with the
  difficulty's name at the end of the row. Winning it again on an easier difficulty keeps the better
  star. Missions won in an earlier build have an outlined star and read "Won".
- The mission list has a Campaign and a Custom side. Custom lists the missions of every mission pack
  that is on, under headings with the pack's name. Two packs can use the same map file names.
- The main menu has a Statistics page, for this PC only. It shows games, wins and time for skirmish,
  LAN and online games and campaign missions, the favorite country, the best score, what was
  destroyed and lost, and the last ten matches. A mod has its own figures. A match counts when it
  finishes or is left after two minutes; spectating, replays and matches that go out of
  sync do not count. Reset asks first. The figures are in `Statistics.ini` in the user folder and are
  never sent anywhere.
- There is a new setup program in the style of the game, which also repairs and removes OpenYR.
- Mods are installed on the Mods page of Options, from a folder or a zip. The launcher no longer asks
  which mod to play.
- The Mods page has a Browse mods... view with a search box, listing mods from our own list. Get opens
  the mod's page in the browser. When the download finishes, the game finds it in the Downloads
  folder and asks before installing it. It never installs, opens or deletes anything by itself. A .7z
  or .rar file has to be unpacked first, then installed with Install from folder. Installers (.exe)
  are never run.
- The classic menus are hidden until we rework them.
- Ctrl+Shift+C opens a debug console in single-player games, with money, build, damage, super weapon,
  unit and computer player tools.
- Naval transports no longer lead a landing team, as in the original game.

## New in 36.4

- Every player in a match needs 36.4; it does not play with 36.3.
- Multiplayer:
  - Hosts see Mental Omega's own maps again, also when the mod folder was copied in as downloaded.
  - Units no longer jump forward and back while the game waits for another player.
  - The menu during a match has a new layout, with the players, their response times and the connection.
    The battle keeps moving behind it (`LiveMenuBackground=no` under `[Options]` holds the picture still).
  - A new result screen follows a skirmish or network match. Classic menus keep the original one.
  - Sync problems are noticed from the first frame, and the log says more about how they started.
- Support powers (Mental Omega):
  - Tank Drop, Bloodhounds, Terror Drop, Repair Drone, Sweeper Drop and the reinforcement pad deliver their units.
  - Missile Strike and Boid Blitz hit the target instead of exploding over the silo.
  - Mercury Strike and Backwarp no longer swap.
  - Powers whose warhead does no damage, or heals, take effect.
- Missions (Mental Omega):
  - Soviet 23: Fatal Impact [SFATAL] is back in the mission list.
  - We played through nearly every campaign and co-op mission with test scripts and fixed the triggers, boarding,
    mind control and unit orders that stopped some of them.
  - Stalin's Fist repairs vehicles again.
- In game:
  - New aircraft appear on any airfield with a free pad instead of flying in from the map edge.
  - Grand Cannon barrels no longer hang in front of the turret.
  - Transports unload exactly as in the original game.
  - A crash caused by an animation without a type is fixed.
  - Miners that were unloading in a save from an older build are counted again.
- Zip: `Play.bat` and `Quick skirmish.bat` start the game again.
- Reporting: Report Problem in the menu during a game puts everything we need in one file. See
  [Reporting a problem](TESTERS.md#reporting-a-problem).

## New in 36.3

- Multiplayer with Mental Omega: games start when players have slightly different Mental Omega files, as
  long as everyone has the chosen mode and options. If something is really missing, the message names it.
- Installing Mental Omega from a folder: only Mental Omega's own files are copied (no mission packs, CnCNet
  client, saves or programs). The install log lists what was left out.
- Saves: loading a save no longer re-reads every model from disk (much faster with Mental Omega). Saves made
  after some Mental Omega effects ended could not be loaded; they load now. A failed load no longer crashes
  the battle behind the menus. Loading again after a failed load no longer crashes.
- Updates: a failed update now retries, resumes the download and names the server that did not answer;
  details go to the launcher log. Installing a mod from a file no longer freezes the launcher, and Cancel works.
- Missions: Epsilon 24: Babel [EMIGDAL]: the Warp Circuit puzzle responds to the Infiltrator again.
- In game:
  - Vehicles no longer slow to a crawl when crushing sandbags and other weak walls (measured against real
    Mental Omega and Yuri's Revenge).
  - Mental Omega units with poison or energy clouds show their own effect instead of a gray weather cloud.
  - Ordering hundreds of units at full zoom-out no longer causes a lag spike.
  - Classic interface: super weapon timers sit above the bottom command strip instead of under it.
  - Transports unload as in the original game: an amphibious transport or Night Hawk over water travels to the
    nearest shore and unloads there.
- Menus: Mental Omega shows its logo on the Classic title screen.

## New in 36.2

- Installer and mod install:
  - New installs go to `C:\Games\OpenYR` (or the drive you choose). Everything stays in that one folder: game,
    settings, saves, mods and logs. No admin rights are needed and nothing goes to AppData.
  - Installs in the old AppData folder are offered a move to the new folder once; "Not now" keeps it where it is.
  - Installing works across drives and retries when antivirus is still scanning new files. A check runs first
    and lists every problem before anything changes.
  - Every install, update and mod install writes a log in `Logs`. If one fails, the message names the file and
    the Windows error, and Send report uploads the log (only when you click it).
  - An install or update that was stopped halfway is undone or finished at the next start.
- Menus: the battle behind the menus also runs with the Classic in-game interface. With a mod, a map the mod
  ships is listed once instead of twice. The version line reads the right beta.
- In game: fences and other thin map art no longer flicker while the map scrolls at 4K.

## New in 36.1

- Installing Mental Omega or Gedo Edition from the official download (Install from file) works: the launcher
  recognizes the mod by its own files and adds OpenYR's mod.ini itself.

## New in 36

- Menus and settings:
  - Options for testing (defense range, selection order, flat placement grid, separate support-power tab, label
    plates, sidebar sort, original game speeds, battle behind the menus, modern sound mix) moved to a Debug tab
    that shows only with Debug mode on.
  - Autosave is set in minutes (Off, 5, 10, 15, 30; default 10).
  - The cinematic zoom switch is on the Game page, and the camera keeps a scene's zoom after the scene ends.
  - Menu text wraps inside its buttons; the color picker has the menu frame, an OK button, a brightness strip,
    distinct color names and a correct "closest standard color".
  - The battle behind the menus starts again when the saved map is not in the map list.
- In game:
  - The game's own cursor stays on over the sidebar and command bar.
  - The mission score screen hides the sidebar and shows the cursor, so all score values are readable.
  - Fences and other thin objects no longer flicker while the camera moves.
  - Dreadnought and V3 missiles fly along their nose and turn toward the target as in Yuri's Revenge, cast a
    ground shadow, and no longer point backwards.
  - Soldiers and Rocketeers ordered onto an enemy Grinder attack it instead of refusing.
  - Faster drawing on large maps (about 150 to 250 fps in our worst-case test at 4K), and crash fixes for units
    pathing near the map edge.
- Game file name:
  - The game is `OpenYRGame.exe`, not `Game.exe`, so NVIDIA ShadowPlay and GeForce Experience no longer take it
    for another game. The setup and the launcher's update install the new name and remove the old file. A
    shortcut you made yourself to `Game.exe` has to be pointed at `OpenYR.exe` or `OpenYRGame.exe`. A CnCNet
    copy shows Repair copy once; Update copy moves it to the new name and puts the client's own `game.exe` back.
- Mental Omega:
  - ConYard Start gives every house a built construction yard in place of its MCV, for Allied, Soviet, Epsilon
    and Foehn countries.
  - Checked with no input: all 97 campaign missions run on without a crash or an unknown script line, 280 units
    and 133 structures were spawned and drawn, every skirmish lobby option reaches the match, and the four
    factions' computer players build, mine, attack and use superweapons over 25 game minutes.
- Ares:
  - Superweapons that charge and drain (`Money.DrainAmount`) pay every `Money.DrainDelay` frames of their
    remaining active time, and end with an empty charge when the house cannot pay. `Money.DrainStops` is gone.
  - A superweapon with `SW.AutoFire` fires on the frame it is ready.
- AI:
  - Computer players can fire the Risen Monolith, the Flame Tower and other paradrop and drop-pod superweapons
    that name `SW.AIRequiresHouse`; they never fired before.
- Lobby:
  - Skirmish: "Any Allies", "Any Soviets", "Any Epsilon" and "Any Foehn" are listed with the countries.
- Fixes:
  - Deploying vehicles (Scorpion Miner, Quad, Boid and the like) unfold into their buildings again instead of
    firing a weapon where they stand.
  - The Foehn spawner structures (Stasis, Confusion and the other grid spawners) fire before their own damage
    animation destroys them, so the grids appear.
  - A computer team that follows a queued route no longer crashes the game when it reaches a route point whose
    target has just gone.
  - No Spawn Previews hides the start markers on the loading screen.
- Saves: the save version is now 188, so saves from Beta 35.3 and earlier do not load. Every player in a
  multiplayer game needs this build.
- Known issues:
  - With Windows HDR on, a dark box can show around a Dreadnought missile in its launch smoke.
  - We have not seen a computer player fire the Risen Monolith or the Flame Tower in a long run yet.
  - The CnCNet room and the LAN lobby with Mental Omega are untested. A LAN game of one person and one computer
    player hung after Go in a check.
  - A few Mental Omega keys are still unread (`Hero`, `LaserInnerSpread`, `BurstDelay` beyond 4), and some unit
    behavior waits for a run of the real game (Cryobeam freeze, Raccoon EMP radius).

## New in 35.3

- Graphics:
  - Explosions and fire no longer show square, cut-off edges while a building is being placed. The placement squares now draw on the graphics card.
  - Setting a rally point or waypoint no longer makes the game draw in software while the line shows.
  - Fire, smoke and effects on a moving unit follow it smoothly between frames instead of lagging.
  - Chinese, Japanese, Korean and other scripts the game font lacks draw from a system font instead of boxes.
- Mental Omega and Gedo Edition:
  - Seven co-op maps that were won or lost at the start now play normally, and two Chrono co-op maps are fixed.
  - In the Soviet Special Op "Eclipse", the area around each Control Center is hidden again after the briefing; a lit strip stayed uncovered.
  - The lobby grays out or hides modes and maps the install lacks, and tidies map names.
  - Co-op and challenge seats are laid out as in the CnCNet client, and co-op computer players are allied.
- Fixes:
  - Settings are saved in the `user` folder again, not the game folder.
  - A crash when a shot landed on the edge of a slope is fixed.
  - Large battles on busy maps run faster: removing or cloaking a unit is about ten times cheaper.
- Version text: a build that is not a numbered beta reads `Dev build after Beta 35.2`, naming the beta it came after.
- Saves: the save format changed (182). Saves from Beta 35.2 and earlier do not load in 35.3.

## New in 35.2

- A mod with no download link can be installed from a zip or folder (From file... in the content window), and the window opens from the Start Menu ("OpenYR content and mods") and from the Mods tab of the settings ("Get mods and game content...").
- With the new interface and the build tabs in a row, the sidebar frame is tall enough again: the scroll arrows sat below it at 1 or 2 rows.
- 3D vehicles and aircraft draw faster: the graphics card batches their drawing and reuses unchanged frames. This applies with "3D vehicles" on.
- Units that enter a grinder are taken in reliably.
- A construction yard no longer flashes while it is active.
- A sinking ship can no longer cause a false out-of-sync report in multiplayer.
- Mods using Ares `Money.DrainAmount` on a charge-drain weapon now pay out the drained credits.
- Saves: the save format changed (178). Saves from Beta 35.1 and earlier do not load in 35.2.

## New in 35.1

- The content window finds the Yuri's Revenge files in Steam, EA app and First Decade copies. Beta 35 reported
  them as missing, because it looked for `audiomd.mix` as a separate file.

## New in 35

- Install and update:
  - OpenYR is 64-bit only. There is no 32-bit build any more. A 64-bit game and a 32-bit game refuse each other
    in the lobby and in a launch-file match, and a replay from the other platform will not play.
  - The `OpenYR.exe` launcher has a content window. It lists the game packages, the places on this PC that hold
    your Red Alert 2 files (Steam, the EA app, the First Decade, discs, or a folder you choose) and the community
    mods, and copies missing files from your own copy. It opens when a required package is missing, or from the
    mod picker's Content button.
  - Mods are installed in the `Mods` folder of the OpenYR folder, and the game and the mod picker look there first.
  - An update downloads only the files that changed.
  - The game window is titled OpenYR.
  - Movies play with our own Bink decoder, so the game no longer needs `BINKW32.DLL`.
- Fixes from tester reports:
  - A crash when an effect animation was deleted while an object still pointed at it is fixed.
  - A crash when a computer unit attacking a tree was hit is fixed.
  - A crash when "Parallel path searches" was on and a game was reloaded is fixed.
  - A planned path (Z) can be closed into a loop, and a band selection through the planning mode counts an empty
    band as a click.
  - The map picture no longer flashes while a mission's camera zoom ends and the map draw is late.
  - Radar blips follow the original's rules for neutral buildings, radar-invisible objects and the fog.
  - Ore and gems are drawn on the radar in the original's fixed color.
  - A Night Hawk lands near the jump jets hovering over water to unload them, and a vessel held by a Giant Squid
    turns to its target.
  - A defeated computer house no longer ends the battle behind the title menus.
  - A mission that gave a computer house `Civilian` units now names the Civilian side's house the way the
    original does (trigger deliveries, driver kills, mutated soldiers).
  - Waypoints past number 701 and three-letter waypoint names are read, as in the original.
  - Loading a game from the menu or a launch file keeps the saved random generator, so the game goes on as saved.
- Gameplay now matching the original:
  - Boris's airstrike: the planes start around one edge cell; the airstrike can flare again and call the next
    strike after the recharge; planes recalled early fly home; a designator that drops its target recalls the
    planes; a strike whose planes have different ammunition is recalled; aircraft on a retreat, paradrop or spy
    mission keep it. A laser line and the "Charging..." message show a refused strike (Graphics > "Show airstrike
    recharge", on by default; a mod can force it).
  - Garrisons: soldiers walk out of an emptied structure, absorbed passengers are set down beside it, garrisons
    outside the playable area are refused, and a team sent to garrison one structure looks again when it is full.
  - Transports and structures: passengers queue up to busy transports and to Unit Absorb structures; a full
    transport releases a queued passenger; allies use grinders, absorbers and bunkers; a busy Tank Bunker drops
    its destination, and a bio reactor skips a structure that is queued up.
  - Jump jet soldiers (Rocketeers) fly on every trip and settle on a free spot; jump jet vehicles keep off bridge
    cells and search every spot as hover units; aircraft keep their momentum on a second move order and idle
    aircraft spread over tiles. Hover units and Kirovs settle on their own cells.
  - Attack-move runs as the original's mega mission over Move and Attack, and an attack-moving Terror Drone
    keeps its target and destination when it leaves a vehicle.
  - Computer players: Yuri's miners keep working on Easy; a coop defeat tests active units, not owned counts; a
    teleporting harvester drops its destination before it searches for ore.
  - The Floating Disc spins and fires at the original rate; chrono-warped infantry and the Legionnaire take the
    original's tint.
  - Prism Tower support scales at 100% by default, as in the real game.
  - A unit told to guard an object that is not allied is given the move order instead.
  - Sounds: copies of one sound over the Limit rank as the original's audio service does; a following one-shot
    sound plays once; a refused ambient loop is asked for every 8 ticks.
- Interface and menus:
  - A tab for support powers beside the build tabs (Settings > Game, on by default; a mod can force it).
  - Settings > Game can show the power surplus and the harvesters beside the credits (off by default; a mod can
    force it).
  - Cameo labels (queue count, Hold, Ready) sit on plates and are easy to read.
  - Text keeps the font of Yuri's Revenge under a mod that ships its own, such as Mental Omega (Settings > Graphics,
    "Original game font", on by default; a mod can force it, and a translation mod may need it off).
  - The sidebar tabs fit, have tooltips, and the leftover overlaps in the in-game interface are fixed. The
    messages are wrapped to the column edge, the FPS counts start below them, and the superweapon column starts
    below the counts.
  - One Multiplayer entry in the main menu opens Online lobby, CnCNet client and Local network (LAN), each with a line
    saying what it does.
  - A Credits screen thanks our testers and contributors: Credits in the main menu, OpenYR Credits under Movies &
    Credits in the classic menu style.
  - The modern in-game interface has redesigned panels with sharp icon sheets, and the radar draws at the screen's
    resolution.
  - A new Interface page in Settings sets the HUD size and offers "Classic panel art", which draws the panel frames
    and the command bar with Yuri's Revenge's own sidebar art.
  - "Movable HUD" on that page (off by default) draws the timers, messages, FPS counts and
    command bar from interface files, and lets parts of the panel be moved, resized and hidden.
- Audio:
  - A modern sound mix (Settings > Audio, on by default): a limiter keeps a busy battle from distorting, 48 sound
    effects play at once, and unit replies have 12 voices of their own. "Speech priority" turns the
    effects down while EVA or a unit speaks. Classic mixes as before. A mod can force either.
  - A mod can name its own music archive with `[Archives] Theme=`.
- Graphics and performance:
  - Zoomed-out maps with many units run faster: voxel units are culled and batched at a 4K view, path searches
    that must fail again are skipped until the terrain changes, removals and target scans skip empty cells, and
    kept GPU tables are compared only after one changes.
  - Ion cannon shockwaves draw in the GPU map pass.
  - Particles use the custom palette of their picture's art section; the Lasher Tank's stray barrel bar is gone
    with the stock art fixes on.
  - Text draws faster, and the player's psychic detectors are found once for each draw.
- Multiplayer:
  - The CnCNet room offers a mod's game modes, with a Mental Omega and Gedo package.
  - A launch-file match and a LAN game refuse a player on the other platform. Everyone needs build 35.
- Modding:
  - Many Phobos and Ares keys are read, among them the attack-move keys, `ExtendedAircraftMissions` with its
    smooth, descent and landing keys, `NoQueueUpToEnter` and `NoQueueUpToUnload`, `CombatAlert`, `CreateUnit`,
    `SubjectToGround`, `LaunchSW`, floating credit text (`DisplayIncome`, `TransactMoney`,
    `LaunchSW.DisplayMoney`, `DrainMoneyDisplay`), `Culling.BelowHealth`, `Rubble.Destroyed`, laser and big laser
    waves, `AmbientDamage` of magnetron and laser waves (only under Ares rules), promotion refusals, and a
    carryall that refuses a vehicle with a parasite inside, and the campaign list keys `CampaignListSize`,
    `ShowSummary` and `Summary`. They do nothing in stock data.
  - The manual lists each key. `docs/TESTERS.md` and the manual's settings page list the player settings.
- Known problems:
  - Saves and recordings from Beta 34.1 and earlier do not load.
  - This build is experimental: the full regression run is still going, so tell us about anything that looks off.
- Saves: saves from Beta 34.1 and earlier do not load in this build (save revision 177). Every player in a
  multiplayer game needs this build.

## New in 34.1 (hotfix)

- A vehicle in a Tank Bunker sits inside it: the front walls cover its tracks and lower hull.
- A Chrono Miner waiting for a busy refinery no longer teleports back and forth in front of it.
- Ospreys and Hornets fly down onto their Destroyer or Carrier before docking, instead of
  jumping onto it from flight height.
- The menu battle shows the same area of map at every screen size: what a 1080p screen shows.
- The "Fix stock art" and "Cameo names" options are gone from Settings; both keep their
  defaults. Performance now comes before Mods in the settings page list.
- Install 34.1 from the setup or zip: Beta 34's update check cannot read hotfix numbers.
  Later builds are offered in the game again. Beta 34 saves load in 34.1; every player in a
  multiplayer game needs 34.1.

## New in 34

- Fixes from tester reports:
  - Edge scrolling at the right and bottom screen edges did not work when the map was zoomed
    (the default at 4K). It works at every zoom.
  - Crates with an armor, speed or firepower powerup were not drawn. They are now.
  - A crash when a carrier's aircraft was removed from the game while still alive is fixed.
  - Selecting units with a click or a box works at every zoom level. Zoomed out with hundreds of
    units on screen, a box now catches all of them. A click or box through the see-through parts
    of the side panel selects the units behind it.
  - The map view no longer shows a magenta frame when a mission's camera zoom ends, a one-pixel
    shake on turning turreted vehicles, a bright strip at the edge of the shroud, or stale
    pictures after a fast scroll or a jump of the view.
  - A crash from very long sonic and magnetron beams, two freezes when a mission script tried to
    destroy an invulnerable unit, and a crash when an effect animation was removed before its
    object are fixed. Soldier reinforcements no longer board a nearby vehicle.
  - Siege Choppers that have flown can land and deploy again.
  - The stock apartment blocks (`CITY01` to `CITY05`) no longer draw as speckled noise.
- Gameplay now matching the original:
  - Terror Drones: the victim does not shoot at the spot the drone jumped from; a drone comes
    out where its victim died; a Service Depot repair or a Grinder kills it; one drone a target;
    no jump at Iron Curtained units; an infected vehicle cannot board a transport or deploy.
  - Vehicles on tracks or wheels (tanks, harvesters) now move at the original speed. They were
    about 14% too fast.
  - Skirmishes and campaigns run at the original rate for each speed setting (60 frames a second
    at Fastest down to 10 at Slowest) and never above it, and the speed slider works in a
    campaign again.
  - Units drop a target they can no longer fire at. A unit on guard no longer locks onto a target
    behind a wall its weapon cannot pass.
  - Tank and artillery shells fired across slopes, cliffs and onto bridge decks hit as they do in
    the original.
  - Low power: the warning plays once for each shortage, and structures no longer take damage
    from it.
  - Ore and gems no longer hurt or heal anything.
  - Harvesters, Service Depots, Grinders and Slave Miners follow the original: slaves return to
    the dock cell and are released as in the original; vehicles stay out of a depot's crane
    columns; a Slave Miner turns north before it deploys; small structures deploy on the
    vehicle's own cell.
  - Boris's airstrike: the marked structure pulses red and a laser line joins it to the
    designator; the strike is called off when Boris dies.
  - Spawners (V3 Launcher, carriers): cannot fire while a spawn is still leaving; recall their
    spawns when they cannot fire; the Boomer's second missile leaves from its own point.
  - Overlapping cloak generators regrow shared cells when one is lost; a damaged Mirage Tank
    stays visible for a moment before it can disguise again.
  - Iron Curtain, mind control, temporal weapons, garrisoned buildings, announcer messages,
    crate placement and the computer players' base building, wall and hunting rules follow the
    original.
  - Mission scripts: more trigger actions, events and team scripts run as in the original, and
    a mission's nuke strike drops from above the target.
  - Campaign: missions give 5000 more starting money on Easy and 5000 less on Hard. Normal is
    unchanged.
- Interface and menus:
  - A plain click on the ground sets the rally point of a selected factory.
  - The battle behind the title menus runs at a fixed normal speed and picks standard maps only.
  - Missions and saved games show a box with the current step and a bar while they load.
  - The mods screen offers to restart the game when the mod list changes.
  - The beta update offer is a panel at the top right of the title menus, with Update and
    Later buttons. The launcher no longer asks at start; `[Update]` `AskInLauncher=yes` in
    `OPENTS.INI` brings the question back.
  - The Display page of Settings opens during a game. Each side's panels in the modern interface
    take a color of their own.
  - Selecting units in a box now picks combat units first (a setting, on by default).
  - The pointer keeps the scroll arrow steady while it rests on a screen edge; it no longer
    flickers there or while the view coasts to a stop.
  - The FPS counts draw below the message list. The mission browser shows no blank rows after
    a group is folded.
- Graphics and performance:
  - A structure with a custom palette keeps it under the Force Shield tint, and its animations
    take the tint.
  - Optional GPU voxel drawing (`GpuVoxels=yes` under `[Video]`, off by default) takes its
    sharpness from the zoom unless `GpuVoxelScale` is set to 1 to 4, and always draws units
    straight into the map picture. The `GpuVoxelPath` setting is gone.
  - Units and buildings are drawn on the GPU by default. Please report anything that looks
    different from Beta 33. `GpuRender=no` under `[Video]` turns it off.
  - Scrolling a zoomed-out map is much faster, most of all on 4K screens. Zoom changes, day and
    night changes and light sources redraw less of the map.
  - Zoom-out is limited to the view of the original at 2560x1440 by default; a switch in
    Settings allows a 4K view, and nothing goes further. Scripted mission cameras are not limited. It also uses less
    memory.
  - On a computer with two graphics cards the game can draw on the faster one (Settings,
    Performance tab, "Fastest graphics card").
  - Steadier frame pacing, loading and quitting a large mission are faster, and the FPS readout
    counts the game rate over a full second.
  - Ctrl+Shift+P shows a performance overlay (Basic, Detailed, off). For a performance report,
    send a screenshot of the Detailed overlay.
  - Parallel path searches (Settings, Performance tab, off by default) shorten the longest
    frames in large battles. Campaign and skirmish only; please report odd unit movement with
    it on.
  - Soft shadows, glow, shockwaves, water ripples, cloud shadows and weather are removed from
    GPU drawing. Their lines in a settings file are ignored.
  - If the graphics device is lost (a driver reset or a display change), the game restarts its
    renderer instead of closing.
- Multiplayer:
  - A game started from a launch file (the CnCNet client route or the built-in lobby) refuses
    to start when the players' builds, game data or mods differ, and names the difference.
  - Every human player's shroud is the same on every machine, and a unit sent to a cell outside
    the map no longer puts a game out of sync.
  - The built-in CnCNet lobby sets its look-ahead from the measured round trip.
- Modding:
  - Many new keys for Mental Omega and similar mods, including Ares and Phobos keys; they do
    nothing in stock data. Mods can name their own base files, archives and included INI files,
    and the skirmish lobby offers a mod's game modes. The manual lists each key.
  - `StockArtFixes=no` under `[Video]` restores the original apartment block palette; it applies at the next start.
- Known problems:
  - The restart after a lost graphics device has been tested by simulation only. Please tell
    us if it happens to you and what the game did.
  - Losing the graphics device (displays switched off, a driver update, sleep or remote
    desktop) no longer closes the game: the picture freezes for a moment and comes back. If the
    game asks whether to keep waiting, check the display is on.
  - Terrain may look slightly approximate while the map light changes and settles after it.
    Please report terrain that stays wrong.
- Saves: saves from Beta 33 and earlier do not load in this build. Every player in a
  multiplayer game needs this build.

## New in 33

- Gameplay:
  - Kirov Airships and Siege Choppers built at a war factory now leave it and take orders.
  - Idle Rocketeers fire at enemies in range after a move order.
  - Hovering units follow a full waypoint path.
  - Planned orders (Z) wait until a unit finishes its current order, so soldiers still board
    transports.
  - Vehicles enter a Tank Bunker as in the original.
  - Paratroopers land inside the playable area.
  - V3 rockets and Dreadnought missiles explode at their nose, and no longer blow up at launch
    when aimed at high ground.
  - Spy disguises fool the disguised house's allies.
- Graphics: the Allied Construction Yard no longer flickers when placing a structure;
  Force Shield and Iron Curtain effects cover the whole building; laser and bolt weapons use
  their glow setting; the menu background pans smoothly.
- Lighting and random maps: map lighting and generated maps now follow Yuri's Revenge
  (missing `[Lighting]` values, ion storm and Dominator lighting, `RMGMD.INI`).
- Interface: drag selection works below the bottom panel. The command bar Beacon button
  works. Canceling Settings restores the sidebar rows. Reset updates the defense range option.
- Fixes: crashes from zoomed-out screenshots and out-of-range `GameSpeed` values.
- Modding: new `ParadropInUsableArea=` and `BodyFrameFromIdle=` keys; `Emissive=` now applies
  to laser and bolt weapons.
- Saves and recordings from Beta 32 are not compatible. All players in a multiplayer game need
  this build.

## New in 32

- Replays: turn on Options > Game > "Record replays" and every skirmish is
  saved. The main menu's Replays entry lists them (map, players, date, length, result) and
  plays or deletes one. During playback, Pause or keypad + pauses or speeds it up.
- Custom music: put WAV, OGG, FLAC or MP3 files in the `Music` folder inside the
  `user` folder. The sound options choose the original tracks, the added ones, or both.
- Color picker: the free color picker writes the chosen color as numbers (red, green,
  blue and hex), names the nearest of the eight lobby colors, and shows the shades units are
  drawn in.
- Skirmish alone: a skirmish with no computer players now starts. It ends when the player loses
  or quits, or a map trigger ends it.
- Mission Score screen: a won mission shows Yuri's Revenge's score screen with rank, par
  time, time taken and enemies destroyed.
- Sidebar: the modern build panel lets the map show through. Options > Graphics >
  "Sidebar opacity" sets how much (80% by default).
- Built-in CnCNet lobby:
  - The map picker (also in skirmish and LAN) sorts, has a search box and a filter, and
    shows the file name after a map name that two different files share.
  - The room shows its name, column headings, and each player's side, color and status in
    words. The leave button says Close room or Leave room, Kick Player needs another player
    picked, and a line next to Go! says what is missing.
  - The host can type `/FrameSendRate`, `/MaxAhead` and `/ProtocolVersion` in the room chat;
    the room shows the current values above the chat.
- Units now behave as in Yuri's Revenge:
  - Kirov Airships keep bombing when directly over their target.
  - Computer soldiers on Hunt capture, garrison or plant C4 on their target building, and
    computer GIs on area guard deploy. A deployed GI keeps an attack order only while the
    target is in reach.
  - A tank whose firing spot is blocked steps to the next cell. A Battle Fortress drives
    through any wall.
  - A Chronosphere drops a unit on the cell it was sent to, so a tank sent onto water sinks.
    Chrono Legionnaires board transports, and pick their landing cell when ordered.
  - Jump jets settle on free cells. A Magnetron lets go of a unit when stopped, carries landed
    aircraft, and drops a vehicle onto a bridge deck.
  - Units in the air, or held by a Magnetron, can't start cloaking.
  - An MCV that deploys plays the construction yard's build-up.
  - Only the first unit selected answers. Selecting a whole team gets one reply.
  - Attack-move (Ctrl+Shift) also works on a click on a unit or building, if every
    selected unit can attack, and the pointer is the original turning ring while it is armed.
  - A Kirov, Siege Chopper or Rocketeer that was moved stays at its spot and holds fire until it
    gets an order or is set to guard.
  - Engine and movement sounds follow the unit instead of staying where it started.
  - A spy's view of a building is shared with every player of the same country.
  - Paratroopers from a support power land around the target cell as in the original.
  - A Terror Drone that lands while still moving stays quiet until it stops, as in the original.
  - Observers and defeated players no longer see what other players' factories are building.
- Fixes from tester reports:
  - Allied mission 4 ends when it is won: a deployed Slave Miner no longer counts as a unit.
  - Loading a save with sensor units, or one with a unit sent off the map, no longer fails.
  - A building weapon with no projectile and a jump-jet vehicle with no landing cell no
    longer crash the game.
  - A crash in the built-in CnCNet lobby when a connection was canceled is fixed.
- Animations and effects now match Yuri's Revenge:
  - Destroyed Kirovs, Siege Choppers and Floating Discs fall spinning and explode where they
    land; a Kirov drops its bomb as it hits the ground. A shot-down Rocketeer falls too.
  - Aircraft fly forward while they climb after take-off. Sinking ships and aircraft tip the
    way they face, and a sinking aircraft has no shadow.
  - Chrono Legionnaires and Chronosphere jumps go through the original stages: a pause before
    the jump, the arrival effect, and the Iron Curtain check on arrival.
  - Soldiers play their secondary fire, paratrooper landing and jump jet turning animations,
    and the virus cloud shows where a Virus kills.
  - Destroyed buildings play their death sound, buildings without a build-up sound play the
    construction sound, and the superweapon building animations end as in the original.
  - Veinhole monsters sit at the right height and their veins grow at the set rate. Ore
    twinkles, and trees clear the ore under them.
- On-screen markers now match Yuri's Revenge:
  - The group number sits in a small box at the left end of the health bar.
  - Transports show one pip per passenger slot, harvesters show gems and ore apart, and
    V3 launchers, Dreadnoughts, Carriers and Yuri show what they carry or control.
  - A small cross or spanner beside the health bar shows a unit that heals itself.
  - The repair wrench sits on the building with no offset; there is no power-off icon, as in
    the original. Ammo rows have one pip per shot.
  - The rally line is a dashed line in the player's color with a dark edge under it.
  - Waypoint paths show only in planning mode (Z), with the original numbering.
- More crash fixes: a Psychic Dominator blast that destroys a structure can no longer
  freeze the game, and a one-time nuke no longer crashes it.
- Red Alert 2 missions: every Red Alert 2 mission can now be won, and winning one starts
  the next.
- Mod setting: `UndeployScattersInfantry=yes` makes soldiers step aside when a building is
  sold back into its vehicle, so a sold Slave Miner keeps its slaves. Off by default, as in
  the original.
- For mod makers: a weapon with no `Projectile=` or `Warhead=` gets a default one instead
  of crashing the game later (the original crashes).
- Saves from Beta 31 don't load in this one, and replays from earlier builds don't play.

## New in 31

- Problem reports: after a crash or freeze, or after an online match that went out of
  sync, the game asks whether to send the logs to us. Nothing is sent unless you say yes. The
  logs contain player nicknames and details of your PC, such as its Windows version, processor
  and graphics card. `ReportUpload=never` under `[Options]` in `RA2MD.INI` stops the question;
  `ReportUpload=always` sends without asking.
- Defense range: selecting an own powered defense draws a ring at its weapon range.
  The "Defense range" switch turns it off; it starts on in the modern
  interface and off in the classic one.
- Classic menus: every classic screen fits at 800x600 and larger sizes, and the Skirmish
  setup no longer covers the title logo.
- Keyboard page: it says why a key can't be bound, and names commands that a reset or a
  scheme change leaves without a key. Holding Ctrl and Shift while clicking the ground still
  gives attack-move in both schemes.
- Fixes from tester reports:
  - Harriers and Black Eagles are limited to the number of free airfield pads.
  - A Crazy Ivan in an IFV sets off its bomb when the IFV is destroyed, and an Ivan clicked
    on a friendly transport boards it.
  - Rocketeers take off as they leave the barracks.
  - A deploying Siege Chopper ignores move orders and doesn't land on water.
  - A nuke launch plays the air-raid siren.
  - A spy copying a disguised spy takes on that spy's disguise.
  - Passengers can't fire from a transport that a Chrono Legionnaire is erasing.
  - Repair missions use only the player's own repair depots, and clicking the primary factory again
    keeps it primary.
  - Turreted vehicles no longer show colored noise during a chronoshift.
  - Cursors past the first few hundred frames draw again, and attack-move shows the attack
    cursor over the shroud.
- Online: the built-in lobby won't start while a player is on a different OpenYR build,
  and a player who leaves no longer stalls the others. Out-of-sync reports hold more detail.
- Saves from Beta 30 load in this one.

## New in 30

- Online lag: built-in CnCNet matches use adaptive network timing instead of Yuri's
  Revenge's fixed online timing, so orders respond much faster. Only the host's setting counts;
  `TimingPolicy=Gamemd` under `[CnCNet]` in `RA2MD.INI` switches back.
- Mission end: winning or losing a mission shows Yuri's Revenge's banner pictures
  ("Mission Accomplished", "Mission Failed", "You Are Victorious!", "Game Over"), centered in
  the map area.
- Speed: the game sends only the changed parts of the screen to the graphics card, so the
  screen can update far more often, most of all when zoomed out.
- Menus: the battle behind the menus always runs at 30 frames a second. The modern main
  menu fits all its buttons, and the modern network room is the size of the skirmish lobby,
  with a labeled Kick Player button.
- Saves from earlier betas don't load in this one.

## New in 29

- CnCNet lobby: OpenYR can host and join CnCNet games itself. See
  [the built-in CnCNet lobby](TESTERS.md#built-in-cncnet-lobby-experimental).
- Superweapons: a superweapon in a building that a Chrono Legionnaire is erasing pauses and
  can't be fired until the erase ends or stops, as in Yuri's Revenge.
- Factories: a Kirov and other flying or hovering units leave the war factory facing the
  right way and from the right place, then go to the rally point. Repair depots and cloning
  vats take rally points.
- Magnetron: it lifts, carries and drops vehicles as in Yuri's Revenge. A vehicle dropped
  on water sinks, and one dropped on a building or a cliff explodes.
- Fixes:
  - A building starts its build-up animation as soon as it is placed.
  - Box selection, and next and previous unit, skip a Slave Miner's slaves.
  - Shut-down vehicles spark and draw darker.
  - A Boomer no longer picks land targets on its own.
- Saves keep the Beta 27 format.

## New in 28

- Audio: Settings > Audio has separate sliders for unit voices and for movies. The
  Voice slider is now called EVA and covers announcements and taunts.
- Camera: the zoom-out stops where the whole map fits, and the view stops at the map's
  right edge under the panel. Scripted scenes zoom to a 1600x900-sized view and give the
  player's zoom back afterwards; Options > Accessibility turns this off.
- Fixes from tester reports:
  - The chronoshift swirl covers the whole map view, including the bottom rows.
  - Dreadnought missiles dive over several cells instead of dropping straight down.
  - The superweapon target ring and the building placement footprint stay under the pointer
    at every zoom, and letting go of the mouse over the panel no longer places a building.
  - The minimap no longer shows other players' units under the shroud.
  - The Grinder's spiked rollers are back.
  - Units no longer walk through the Service Depot's crane.
  - Turrets no longer leave highlight trails when the view scrolls with HDR highlights on.
  - Parked jets draw on top of the airpad.
  - A teleported soldier or vehicle shows half see-through until it can act again.
  - A building being erased by a Chrono Legionnaire gives no power and uses none.
  - The game no longer closes when the zoom changes as a chronoshift ends.
- The game's program file has the OpenYR icon.
- Saves keep the Beta 27 format.

## New in 27

- Co-op matches play as in Yuri's Revenge: every person and computer player on a side is
  allied, players start at their own positions, the computer players band together, the
  briefing opens from the sidebar, the co-op campaign picture shows while the match loads, and
  a win by any person on a side wins for the whole side.
- Menus: the modern menus have solid panels, larger buttons and the game logo, and the
  skirmish lobby, network lobby, CnCNet page, Settings and dialogs match them.
- Fixes:
  - The game no longer closes when a chronoshifted soldier lands, or on maps with a broken tile.
  - An Ivan bomb goes off when the unit carrying it is destroyed.
  - An engineer sent into an allied building stays alive.
  - The radar's ground colors match the original, and units that show on the radar stay
    hidden under the shroud.
  - The sidebar orders its pictures as Yuri's Revenge does, and the superweapon tab flashes
    when one is ready.
  - Holding the attack-move key gives attack-move and its cursor.
- Animations: many more match the original, among them death animations, sinking ships
  and aircraft with wakes, the Iron Curtain and berserk tints, laser beams, debris and craters,
  building fires, buildings being sold or frozen by a temporal beam, and soldiers in water.
- For modders: many more rules and art keys are read, such as DeployFire on every vehicle,
  art `Palette=` on buildings, turret recoil and the game mode's own rules file.
- Saves from Beta 26 do not load.

## New in 26

- Fixes from tester reports:
  - Spies enter enemy buildings again on a click, so they can steal veterancy, cut
    power, steal money and so on.
  - Kirovs and other hovering units reveal the map while they fly, not only when they stop.
  - Boris's airstrike recharges from when the last MiG leaves, the MiGs are called when his
    laser shot lands, and the target is tinted while the strike comes in.
  - Yuri's infantry inside a Bio Reactor no longer count as alive for "all units destroyed"
    wins. When Yuri sells his base, the soldiers it lets out still have to be killed, as in the
    original.
  - Health bars and other markers draw over buildings instead of behind them.
  - Tesla Reactors show their electricity, and the Radar Tower's dish draws correctly: building
    animations were hidden behind their own building.
  - The Service Depot stops its idle animation while it repairs.
  - The map "Anything is Possible" loads instead of closing the game.
- Still looking at: SEALs and the bridge huts. In our tests a SEAL sent into a hut from
  nearby ground blows the bridge; if yours doesn't, tell us where the SEAL stood and what the
  cursor showed.
- Saves from Beta 25 do not load.

## New in 25

- Fixes from tester reports:
  - Units can be ordered onto bridges again, not only across them.
  - Shipyards keep their crane and arch after building a ship, and damaged ones use their
    damaged animations. A damaged Service Depot does too.
  - Shipyard rally points can be set on water.
  - Tanks and War Miners board the Amphibious Transport, on the beach or in the water.
  - Submarines and other cloaking units on guard attack enemies on their own.
  - A Boomer firing cruise missiles stays surfaced for the whole attack, as in the original.
  - In Allied 7, Yuri no longer sends engineers for the oil derricks before the player finds them.
    Neutral buildings never reveal the map, as in the original.
- Stricter checks on map, model and archive files from the internet, with a
  line in the Debug log naming any file that is refused. Every original game file passes.
- Saves from Beta 24 do not load.

## New in 24

- Menus in OpenRA's style: a silent computer battle plays behind the menus on a random map big
  enough to fill the screen, and a new one starts when a side wins and after each game. Turn it off with Options >
  Display > "Battle background". Tell us if the menus feel slow while it runs.
- Menu colors: Options > Display > Menu theme picks Allied, Soviet or Yuri colors, or
  Random, a new pick at each start of the game.
- Settings screen: a tab column on the left, full-window pages with section headings, and
  Reset to defaults, Back and OK along the bottom. Back now throws away changes on the Game and
  Audio pages. New tabs: Graphics and Accessibility.
- New settings: brightness and gamma, a color-blind correction, HDR output (Automatic, On or
  Off), a frame rate limit, Show FPS, screen shake, and a pixel-perfect font switch. New defaults:
  the desktop resolution, V-Sync on, the Windows pointer, the modern in-game interface.
- Player colors: both lobbies have one color button that opens a picker with the usual
  colors, color-blind-safe presets and any other color. The lobbies remember the last map
  and options, and the LAN host remembers its last map.
- Keys: the Keyboard page is rebuilt with two keys per command. New: attack-move, the side
  mouse buttons and the wheel, and grid building (hold Caps Lock and press a key to build the
  matching sidebar cameo).
- Mission browser: Single Player > New Campaign lists every mission in folding groups, Allied
  and Soviet, with its loading picture and briefing. Pick one, set the difficulty and press Play;
  it remembers the last pick.
- Red Alert 2 campaign: when a campaign list names Red Alert 2's missions, as the CnCNet
  client's does, all 26 now start and play, and the browser shows them under their real names.
  Their pictures come from Yuri's Revenge's files, so some show a Yuri's Revenge mission's
  picture. Their in-game briefings and movies are not done yet.
- Waypoints for aircraft: planes with limited ammo, such as Harriers, now accept waypoint
  paths. They fly back to reload when they run low and then carry on with the path. The original
  game refused this; a mod can turn it off with `AircraftWaypointReload=no` under `[General]`.
- Crash fixed: a unit leaving a war factory with no health no longer crashes the game.
- Aircraft picking: a click on a Kirov or other aircraft's body selects it, even over a
  building. Turn it off with Options > Game > "Easy aircraft selection".
- Score screens: the campaign results and multiplayer score screens use Yuri's Revenge's art
  and music.
- Superweapons: the target radius and force shield cursors show, the timers stay readable when
  zoomed, a Chronosphere-moved unit appears with the warp-in animation and waits before it can
  move, and teleporting units jump at once.
- Units and effects: unit voices play; Terror Drone victims rock on each bite; the Floating
  Disc draws its laser; spinning turrets keep turning while they have a target; the Magnetron drops
  vehicles it lets go; mind control links arc as in the original; waypoint markers and path lines
  look as in the original; harvesters show the ore-gathering effect; barrel recoil and bunkered
  vehicles face as in the original.
- Fixes from tester reports:
  - Opening Settings while the menu battle runs no longer crashes the game.
  - Each Settings tab opens its own page, so Keyboard opens the key bindings.
  - A waypoint path that ends in an attack: the whole group attacks, instead of half of it
    wandering off.
  - Viruses no longer pick vehicles as targets on their own.
  - Only the player's own units play their hurt and death voices, as in the original.
  - Buildings that can't be selected, such as the Parliament in London, show their health bar
    under the pointer.
  - Sensors cover the same area as in the original, and any unit with a sensor range uses it.
  - Slaves freed from a destroyed Slave Miner cheer, and the freed-slaves sound plays.
- Freeze reports: if the game stops responding for 5 seconds, it writes a report folder
  `exception-hang-...` in `Exceptions`, even if it recovers. Please send it with the Debug log.
  `HangSeconds=` under `[Debug]` in `RA2MD.INI` changes the time; 0 turns it off.
- Saves from Beta 23 do not load, because saves now keep free player colors.

## New in 23

- Updates: the new launcher, `OpenYR.exe`, offers each new beta when it comes out. Say yes,
  and it downloads the setup from our GitHub releases page, checks the download, updates OpenYR
  and starts it. Say no, and the game starts as it is. Beta 23 itself still has to be installed by
  hand, but later betas can be installed this way.
- CnCNet after an update: your CnCNet copy keeps the old game until you refresh it. After
  each update, open the main menu's CnCNet page and press Update copy. If the page says
  `OpenYRGame.exe` differs from this build's, the copy is out of date.
- Custom maps online: maps from the CnCNet client's map list made with map editors (such as
  Reconcile) failed to load and ended the match at once with a win. They now load as in the
  original. If a map really can't be read, the game now closes instead of starting an empty
  match.
- Tank shading: tanks and other voxel units have the original's shine on the faces turned to
  the light. Before, they looked flat and dark.
- Defense turrets: turrets on defenses only jolt back when firing if the original does, and
  the Grand Cannon's barrel recoils as in the original.

## New in 22

- Transports: when a vehicle is destroyed, its passengers get out as in the original. They
  die instead if it was high in the air or is set to crash, and computer survivors go hunting.
  Passengers always die with an aircraft. A vehicle sent into the grinder is refunded along
  with its passengers.
- Mods that give a vehicle a wreck (`DeathFrames`) can choose whether the wreck lets its
  passengers out, with `WreckReleasesPassengers=`.
- Aircraft leaving the map, balloon units, and selecting units that have not yet entered
  the map now follow the original's rules.
- Sidebar rows: the modern build panel shows four rows of cameos by default and ends
  under its scroll arrows, so the map shows below it. Options > Display > "Sidebar rows"
  sets one row up to what fits the screen, and the panel resizes with the choice. The scroll
  arrows and PageUp and PageDown move a screenful of rows. The options page shows a small
  picture of the panel that changes with the choice, and the setting is grayed out while the
  modern in-game interface is off.
- Setup program: `OpenYR-Setup` finds the Yuri's Revenge install, installs OpenYR in its
  own folder and adds shortcuts. See [Install](TESTERS.md#install).
- CnCNet from the menu: the main menu's CnCNet page makes the CnCNet copy. See
  [Multiplayer](TESTERS.md#multiplayer). `CnCNet setup.bat` does the same without the game.
- Online game speed: online matches ran at about 30 frames a second whatever the lobby's
  speed was, and changing the speed during the match did nothing. Both now work, and the
  fastest speed runs at about 60.
- Fewer pauses online: how far ahead each player's game may run, and how often moves are
  sent, now follow the original. Short pauses in online matches should be less noticeable.
  Tell us if a match feels worse than in build 21.
- The CnCNet lobby's Super weapons option now works. Earlier builds ignored it.
- Chat lines are limited to 97 characters, as in the original.
- Two animations used on city maps were invisible. They now show.
- Saves from build 21 do not load.

## New in 21

- Shots, waves, beams and firing particles start at the weapon's mounting point, as in the
  original. Infantry inside a transport fire from their seat's mounting point.
- Target scanning for units on guard, moving or harvesting now runs on the original's
  timer, from the main game update. Structures on guard scan out to their weapon range.
- Spawned aircraft and missiles (carriers, V3, Dreadnought) launch from the original's
  points, and spawned cruise missiles play the take-off animation, as in the original.
- Prism tower support beams fade out over their duration, and structure lasers sit at the
  original's height on screen.
- Lasers drawn in house color use the original's color mix, and V3 rockets start their
  take-off animation as in the original.
- Mirage tanks disguised as trees can be clicked and picked up by the select-same-type key
  again. The select-same-type key (T) first picks matching units on screen, and a second tap
  widens to the whole map, as in the original.
- Weapons on vehicles whose art sets `TurretOffset` fire from the original's point when the
  turret faces away from the hull.
- C4: a second saboteur reaching a structure that already has a charge no longer resets
  its timer or takes the kill credit.
- IFV gunners: a temporal (erasing) hold on a target and the reload in progress carry
  over when the gunner boards or leaves, or when the IFV is destroyed.
- Saves from build 20 do not load.

## New in 20

- Sidebar: each tab holds up to 75 cameos, as in the original. Mods that need more can set
  `LargeSidebarStrips=yes` in `[General]` for up to 225.
- Garrisoned buildings keep their turn order of which occupant fires next when one leaves.
- Sinking and destroyed units, and anything outside the map's playable area, no longer show
  on the radar.
- Losing a tech building (for example the Battle Lab) now removes the cameos it unlocked,
  and cancels anything of those types still being built, with a refund.
- Yuri's Gattling Cannon and other gattling structures now spin their barrels while
  firing, as in the original.
- Units choosing a target from nearby cells now pick the most threatening one rather than
  the last one checked.
- Overkill: units with `VHPScan` set in the rules now judge a target by its health after
  the shots already fired at it land, as in the original. With `VHPScan=Strong` they pass
  over a target those shots will kill.
- Units on area guard look for new targets on a short timer, as in the original, instead of
  every frame.
- Firing flashes and electric bolts start at the weapon's mounting point, as in the original.
- Units that can be built through PrerequisiteOverride (the Navy SEAL, Chrono Legionnaire and
  Yuri on the campaign maps that grant them) now become available to the owner of the building
  that grants them.
- Shots start moving on the next game update after firing, as in the original, rather
  than jumping ahead on the frame they are fired.
- Saves from build 19 do not load.

## New in 19

- Concrete low bridges (Soviet mission 4 and the EB3 map have them)
  can now be damaged by weapons, dropped with C4 on their repair hut, and repaired by an
  engineer, as in the original.
- Wood low bridges take one hit per weapon impact instead of two, so they last as long as in
  the original.
- Engineers clicked on a bridge repair hut owned by the civilians now walk to it and repair
  the bridge.
- When a garrisoned civilian building is abandoned and goes back to the civilians, it now
  raises a radar ping with the "structure abandoned" line.
- Multiplayer game modes: the launch file's `GameMode` (the CnCNet spawner's key) now picks
  the mode from MPModesMD.ini. Unholy Alliance starts each player with all three MCVs, Free For
  All and Cooperative forbid alliances, and in Cooperative the allies win together. An unknown
  or missing mode plays as Battle, as before.
- Saves from build 18 still load.

## New in 18

- Defeat: a defeated player's remaining units and buildings are destroyed in one go, as in
  the original, including ones in transports or under repair. Units another player has
  mind-controlled stay with that player.
- End of a match: a defeated player watching the match sees the "you have lost" caption
  without the voice. If a player wins and loses on the same frame in skirmish or multiplayer, the win
  counts. A match with nobody left playing ends at the first defeat, as in the original.
- Classic sidebar: in a campaign, the button left of Options opens the mission briefing.
  The scroll arrows are the right way round, move a full screen of cameos per click, and are
  grayed out when everything fits. Empty tabs can no longer be clicked, and the sidebar switches
  to a tab that has something to build. Tabs, arrows, repair and sell play their click sounds,
  and the briefing and Options buttons, tabs and arrows have tooltips.
- Saves from build 17 do not load.

## New in 17

- Defeated in multiplayer: a defeated player keeps watching the match with the map revealed, as in the
  original. Beacons, planning, the unit-cycling keys, cheering and the game speed setting are
  off for that player until the match ends.
- Planning mode shows the original's hint messages: how to use it on entering and leaving
  it (once per mission), and why an order was refused. As in the original, stop, scatter, deploy
  and guard are refused while planning, and aircraft and buildings cannot take a plan. A unit
  holds up to 16 planned orders, and up to 128 units can have plans at once. Nothing can be
  added after an order that ends the plan (entering, capturing) or repeats forever (attacking or
  guarding a spot).
- Radar events (minimap pings, the "under attack" warnings and the space-bar jump) follow
  the original's rules for colors, how long a ping stays, and when a repeat is skipped. The
  space bar steps back through recent events. Superweapon launches, units lost, new units from
  a factory, repairs, spies, captures and bridge repairs now raise their ping, and their EVA line
  plays only with it.
- Saves from build 16 still load.

## New in 16

- Multiplayer: fixed a rarer desync where defenses could pick different targets on each
  player's machine. Units that have just been built or placed can now be targeted at once,
  as in the original.
- Modern sidebar: the beacon button now places a beacon (multiplayer only), and the power
  button now switches buildings on and off. Repair, sell, power and beacon buttons light up while
  their mode is on. Choosing another mode, a building or a superweapon, or right-clicking, cancels
  beacon placement. The keyboard options' reset button now reads "Reset to YR Defaults".
- Beacons: EVA now announces a beacon the player places ("Beacon placed") and one an ally places
  ("Beacon detected"). As in the original, only the player who places a beacon hears its
  sound.
- Saves from build 15 still load.

## New in 15

- Planning mode plays its start and end sounds with a message, and a sound for each added
  order. An order whose target is gone is skipped instead of canceling the whole plan. Stop,
  scatter, deploy, sell and the other plain orders clear a unit's plan, as in the original.
- Bridges: C4 on a bridge repair hut beside a high road bridge drops the span, and anyone
  on it falls.
- Beacons (multiplayer): press B, then click the map to place a beacon your allies see on
  the map and radar. Select your beacon and press Enter to give it a message, or Delete
  (numpad .) to remove it. Up to three beacons each. Everyone in the game needs build 15.
- Saves from build 14 do not load.

## New in 14

- Keys match Yuri's Revenge: every command has the original's default key. The Q, W, E and
  R sidebar tabs and Planning mode (Z) now have their keys. Added T (select all of this type
  on screen), P (select armed units) and Y (select by rank). Changed keys are kept.
- Multiplayer: network games stay in sync through a CnCNet-style relay, malformed network
  packets are dropped instead of crashing the game, and spectators from a launch file are
  seated as spectators. Fixed a desync where a computer's capture roll or a Mirage's disguise
  differed between players. A rarer desync is still being tracked down, so please send both
  players' logs if a game goes out of sync.
- Anti-air units in mods no longer pick ground targets on their own.
- Saves from build 13 should still load.

## New in 13

- More debug keys: fast-forward, heal, promote and destroy; see [Debug mode](TESTERS.md#debug-mode).
- Planning mode draws each unit's planned route on the map, and turns off when you load a
  save.
- Paradrop planes sent at a target near the map edge make their passes and fly off, instead
  of hovering at the edge.
- Mind control: civilian and other buildings without their own setting can no longer be
  taken, as in the original game. Harvesters stay immune.
- Chrono weapons: a unit being erased ignores ordinary hits and healing, as in the original.
- Owner changes: a building taken by mind control, a Psychic Dominator or a mission trigger
  now hands its factory and build-time records to the new owner, so the old owner no longer
  builds faster from a factory it lost. An aircraft on a helipad changes owner with the pad.
- Bridges: railway bridges are recognized on every map, so a bridge hut drops the span as in
  the original, and an engineer sent into the hut repairs it.
- Saves from build 12 should still load.

## New in 12

- Debug mode for testing; see [Debug mode](TESTERS.md#debug-mode).
- War factories: only one factory of each kind is primary, as in the original game. A
  captured or mind-controlled factory no longer keeps the old owner's primary flag.
- Paradrop planes no longer circle or hover over the map after dropping.
- Virus poison clouds grow, drift and hurt infantry again.
- Mirage tanks: a computer Mirage shows as a tank for a moment after firing; the player's own Mirage
  shimmers and shows as terrain for part of each cycle; allies see the disguise; a hit drops it.
- Rocketeers keep their speed when given a new order, and when stopped they glide to a
  nearby cell and hover there.
- V3, Dreadnought and Boomer: Stop now cancels missiles that have not launched yet.
- Chrono Miners no longer teleport while a Magnetron holds them.
- Magnetrons no longer target infantry, and computer units no longer shoot at harmless
  neutral buildings.
- Spy planes and other planes enter and leave from the side of the map the original uses.
- Saves from build 11 do not load.

## New in 11

- Destroyers launch their Osprey at submarines, and a carrier or destroyer waits for its
  aircraft to be rebuilt before firing again.
- Walls and cliffs block shots. Units, defenses and patrols no longer fire through walls or
  up cliffs that stop their shells; infantry bullets are blocked by both. Units move to a clear
  spot when they can. Artillery and missiles still fly over.
- Captured construction yards build their own side's structures (Allied 7, Soviet 7).
- Ships and defenses build in their own queues, alongside vehicles and structures. A finished
  destroyer no longer stays stuck in the naval yard.
- Sidebar tab keys: Q, W, E and R show the structure, defense, infantry and vehicle tabs.
- Planning mode: hold Z (or use the planning button) and give orders; they run one after
  another when you let go.
- Range ring: placing a defense shows its range, as in Yuri's Revenge.
- Anti-air: the empty and Guardian GI IFV fire at ground and air units again. Units and
  defenses only show the attack cursor on targets their weapon can hit, and anti-air-only
  defenses show none over aircraft.
- Garrisons: holding Ctrl over a building a soldier could garrison shows the attack cursor.
  Garrisoned buildings show their occupied look, animations and muzzle flashes.
- Flak and torpedoes burst at their aim point, and flak no longer snaps onto its target.
- Paratroopers fall under an opened canopy with their shadow.
- Cloaked units uncloak to fire as in the original game, and computer units on a move order
  no longer stop to shoot at everything they pass.
- Deploy key with some soldiers dug in and some not deploys only the ones still standing.
- Rocketeers told to stop glide to the middle of their cell and hover there.
- Floating Disc fires its laser at its proper rate instead of several times a second.
- Mission Select / campaign: missions without map selection art continue to the next mission.
- Allied 1 no longer hangs when its train bridge is hit.
- Battle Fortress: destroying one with soldiers inside no longer crashes the game (Soviet 2).
- Loading a save no longer wins Soviet 2 (or another mission) on the spot or replays its
  intro.
- Soviet 4: loading a save after a nuke or other radiation no longer crashes the game.
- Power bar sits beside the sidebar at the original game's size and is drawn over it.
- Saves from build 10 do not load.

## New in 10

- Mission Select on the campaign screen starts any mission at any difficulty.
- Campaign progression: a won mission now finds its next mission. Before, the game said it
  could not start map selection and replayed the mission. On installs without the CD's map
  selection movies the globe screen may still fail to open; tell us if you see "Unable to
  initiate Map Selection!" and which version of the game you have.
- Tanya and other C4 soldiers shoot barrels and other structures that cannot take C4
  instead of walking into them.
- Service depots repair only the vehicle on their first pad, as in the original game.
- The launcher keeps your saved settings, so the modern in-game interface option sticks.
- Vulkan: zooming the map or switching away from the game no longer crashes it when
  Graphics API is set to Vulkan.

## New in 09

- Soviet 1 sends the transports and reinforcements the mission expects.
- Computer players without a set start position start on open ground they can build on.
  Before, one could start boxed in at the map edge and never deploy its MCV.
- Modern interface (preview): Options > Display > "Modern interface",
  then restart. The map fills the screen. Building, the radar, power and credits sit in one
  framed panel at the top right, and the command bar sits in the bottom-left corner as a strip
  of icons. Hover over a cameo to see its cost and power. The panel's top row holds place
  beacon, sell, power down, repair and options; place beacon and power down do nothing yet.
  The credits and power numbers carry a $ and a lightning bolt, and an icon's edge lights up
  under the pointer. The icons are drafts. It is off by default; tell us what you think of it.
- Command bar tooltips: hovering over a command bar button names it, as in Yuri's Revenge.
- Allied 1 no longer freezes on the capture of one particular tech power plant.
- Soviet 5: Yuri's slave miners deploy where they stop instead of driving back and forth.
- Units on Area Guard chase a little further from their post before returning (1.1 times
  their guard range instead of 0.75), and units guarding another unit stay within 2 cells of
  it, as in the original game.
- Skirmish: when one computer player is defeated, the others no longer ally with each
  other and turn on the player together. They keep fighting each other, as in the original game.
- Ore Purifiers pay their full bonus on every load, as in the original game. Before, a
  small load could earn no bonus.
- Allied refineries: ore a harvester unloads at an ally's refinery pays the ally, as in
  the original game.
- Self-healing units and veterans with self-heal, such as the Apocalypse tank, heal to full
  strength, as in the original game. Before, they stopped at half strength.
- Settings during a game: the Display page now opens from the in-game options too, so you
  can change the resolution mid-mission. It also has full screen or window, vertical sync,
  the scaling filter, whole-step scaling, smooth motion, pointer size and the graphics API (the
  last applies after a restart). The Game page adds Rally With Force-Move, Play In Background,
  Sort Sidebar and Autosave. Please try switching between full screen and a window in a game.
- Sonic waves from the Dolphin and the Boomer last about 1.5 seconds, as in the original
  game. Before, each shot lingered for about 7 seconds and did several times its damage.
- IFVs and Prism tanks pick targets that their current turret's weapon can hit.
- Harvesters queue for a busy refinery in the same spot as in the original game.
- Number rounding matches the original game in more places: distances, ballistic arcs
  and most rule values are worked out as Yuri's Revenge does, so weapon ranges, build times
  and damage come out the same to the last point. Tell us if anything feels off by a little.
- Giant Squid grabs a ship, shakes it and bites it every few seconds, and sinks a badly
  damaged one, as in the original game.
- Computer base building: a computer player builds around its starting point when the map
  gives it no base center, as in the original game.
- Computer aircraft left on guard no longer hunt the player's ground vehicles and harvesters. The
  original game's search only finds vehicles standing on bridges, so we now do the same.
- Visceroids: soldiers killed by gas or Tiberium no longer turn into visceroids. The
  original game never does this.
- Shrapnel throws its full number of pieces, landing the spares near the impact.
- Disk lasers (Yuri's Floating Disc) get their veterancy and firepower bonuses.
- Inaccurate weapons no longer snap onto the unit they were aimed at.
- Sonic and magnetron weapons fired at a target closer than about one cell do nothing, as
  in the original game.
- Grinders and Bio Reactors: units sent to one pick the same building as in the original
  game.
- Battle and tank bunkers: only vehicles with a turret, and no hover vehicles, enter a tank
  bunker. Computer teams pick the same bunker or garrison as in the original game.
- Gas kills count for the player who released the gas.
- Terror Drones and the Giant Squid leave their victim stunned for three reloads when they
  let go, as in the original game.
- Facing and aiming use the original game's angle tables, so units may turn to very
  slightly different directions than in earlier builds.
- Saves from earlier builds do not load in this one.

## New in 08

- Computer Yuri forms attack and defense teams. Before, it never formed any, sat on its
  money and was easily overrun.
- Computer players no longer send land attacks at an enemy they cannot reach, such as one
  on another island.
- Slave Miners no longer get stuck near their slaves or circle between spots they cannot
  deploy on, so a computer Yuri keeps mining.
- Computer superweapons aim as in Yuri's Revenge: the Nuke and Lightning Storm go for the
  enemy base instead of the map corner, the Genetic Mutator fires when there is enemy
  infantry to hit, and a mission that tells the computer what to target is obeyed.
- Briefing movies no longer crash at 640x480.
- Map triggers that wait for a disguised spy to walk onto a spot now fire.

## New in 07g

- Campaign missions can be won. Several missions could not be finished or declared a loss
  when you won:
  - Allied 1 now moves on after the capture of the tech power plants.
  - Allied 5 and Soviet 2, 3 and 7 now end in a win.
  - Missions no longer lose triggers that belong to a side the player does not play, such as Soviet
    3's Psychic Dominator events and Soviet 7's castle.
  - Allied 1 to 3 no longer corrupt their mission variables.
  - Events that check for a building check the right one.
- Computer teams in missions follow more of their scripted orders: chronoshifting into
  attack, attacking a building at a waypoint, feeding a grinder, garrisoning buildings, going
  after tech buildings with engineers and deploying units. Transports return after unloading.
- Slave Miners deploy on their first try instead of hopping from spot to spot, and their
  slaves start digging straight away and unload instead of standing idle beside the miner, so
  Yuri earns money at a normal rate.
- Play Movies lists only the intro and the campaign movies already seen, as in Yuri's
  Revenge.

## New in 07f

- Settings: in the modern style, Options opens one Settings screen with Game, Display,
  Audio, Keyboard and Mods tabs. In the classic style, Options opens one page laid out like
  Yuri's Revenge's own Options page.
- Refinery requirement: buildings that need a refinery in Yuri's Revenge (War Factory,
  Psychic Sensor and others) need one again; a Slave Miner counts for Yuri.
- Computer Yuri builds its refinery early, its slaves keep mining instead of joining
  fights, and it no longer sells buildings when its Slave Miner packs up.

## New in 07e

- Soviet missions 2 and 7 load with the Soviet sidebar and briefing style.

## New in 07d

- Interface scale: at 4K the in-game interface is a usable size; choose the size in
  Options > Display.
- Loading screens fill the screen height at any resolution, and missions started with
  `Play mission.bat` show their briefing in the campaign's color.
- Skirmish AI: each computer player uses only its own country's attack plans, so it builds
  teams it can fill and spends its money, and a computer Yuri builds Slave Miners whose
  slaves now mine.
- Skirmish lobby: drop-downs keep showing the right value when a color or start position
  moves to another row.

## New in 07c

- Mission triggers use Yuri's Revenge's own numbers, so mission events, objectives,
  timers, reinforcements, superweapon charges and map reveals happen as in the original.
  Before, many YR triggers ran a different action or none.
- Mission timers show their label in the bottom-right timer list and turn red near the end.
- Buildings: Gattling and similar gun barrels sit on their building, Prism towers and
  Tesla coils charge before firing, reactors react to blackouts, superweapons stay dark in a
  power shortage, and the Soviet service depot repairs again.
- Aircraft keep their own airfield pad, take off when sent to another airfield, and fire
  their whole burst in one pass.

## New in 07b

- Cheering: the All to Cheer command (the command bar's Cheer button, or Ctrl+C if your
  keyboard settings leave it free) makes all the player's idle infantry cheer.
- Boris and the Brute use their own firing animation for their second weapon.
- Aircraft fly back to rearm as soon as they have used any ammo, and Rocketeers take off
  to attack.

## New in 07

- All 14 campaign missions load. Allied 5 and Soviet 2, 3 and 7 crashed while loading in
  06b, because their maps name houses Yuri's Revenge's way.
- Harvesters and Chrono Miners unload their whole load at once, as in Yuri's Revenge.
- Aircraft: Harriers and Black Eagles fire as they fly past instead of stopping over the
  target, land only on an airfield, and crash if they have nowhere to land.
- Building animations: construction yards and factories go back to their idle animation
  after building, grinders keep working, refineries show one ore level, bio reactors show when
  they are occupied, and superweapon buildings play their charging and ready animations.
- Infantry animations: paratroopers hang from their parachutes, Rocketeers hover, frightened
  civilians run instead of crawling, and dogs have their own death animations.
- Settings changed in game, such as Sidebar Text, are kept when the screen is left with
  Escape and are saved when the in-game menu closes.
- `Play mission.bat` starts any campaign mission.
- From 06b: Yuri's Revenge menus, the skirmish lobby, campaigns with briefings and loading
  screens, custom `.yrm` and `.yro` maps, the Mods screen, and in-game menus that appear while
  zoomed out.
