OpenYR for Mental Omega and Gedo Edition multiplayer
Build {VERSION}, commit {COMMIT}

This package is a build of OpenYR, our open rebuild of Yuri's Revenge, set up to play Mental Omega 3.3.6 and Gedo
Edition. The skirmish lobby and the CnCNet (experimental) lobby built into the game list their game modes and game
options. The package holds no Mental Omega, Gedo Edition or Westwood files; it uses the ones you already have.

WHAT YOU NEED
- Windows 10 or 11.
- Mental Omega 3.3.6 installed, as the folder that holds gamemd.exe, ra2md.mix and the expandmo*.mix files.
- For Gedo Edition: Gedo Edition 4.0.1 unpacked over that folder, or in a folder of its own.

INSTALL
1. If your Mental Omega folder is under Program Files, copy the whole folder to a place you can write to, such as
   D:\Games\Mental Omega. The setup writes a Mods folder in it.
2. Unpack this package inside the Mental Omega folder, so that OpenYRGame.exe is at <Mental Omega>\OpenYR-GedoMP\OpenYRGame.exe.
   Its files may also go straight into the Mental Omega folder; the setup and the Play launchers find it either way.
3. Run "Set up Mental Omega.cmd" once. It makes <Mental Omega>\Mods\MentalOmega, and <Mental Omega>\Mods\GedoEdition
   when it finds GedoRules.ini in the Mental Omega folder. The big files are links to your own files, so they take
   no extra space (they are copied when the drive cannot link). It also copies your game's lobby files into each
   mod folder: INI\MentalOmegaMaps.ini, INI\Map Code, INI\Game Options and Resources\GameOptions.ini. Nothing in
   your install is changed. If Gedo Edition is in a folder of its own, run the setup from a command prompt with its
   folder: "Set up Mental Omega.cmd" -Gedo "D:\Games\Gedo Edition".
   If Gedo Edition is unpacked over the Mental Omega folder, both entries use Gedo Edition's rules, because the
   rules files in that folder are Gedo Edition's.
4. Start "Play Mental Omega.cmd" or "Play Gedo Edition.cmd".

HOSTING AND JOINING
- Main menu, CnCNet (experimental). It uses CnCNet's chat servers and tunnels. Only OpenYR players can join each
  other; a stock CnCNet client cannot join your room.
- Host: choose Host Game, name the room and optionally set a password. In the room, pick the game mode from the Game
  Mode list, set the game options in the list under it, and pick the map with Multiplayer Map, which lists only the
  maps that mode offers. Changing the mode moves the room to a map that mode offers. When everyone has pressed
  Accept, press Start.
- Join: pick the room in the game list and press Join. The room shows the host's mode, options and map, greyed.
  Choose your side, color, team and start, then press Accept.
- Single Player, Skirmish lists the same modes and options for play against the computer.

EVERY PLAYER NEEDS THE SAME
- Package. Players on another build see a note in the room and cannot get ready.
- Mod: everyone plays Mental Omega, or everyone plays Gedo Edition.
- Map file. The room refuses a player whose copy of the host's map differs.
- Lobby files. A player whose game mode or option files differ from the host's cannot get ready, and the room says so.

KNOWN LIMITS
- The LAN lobby (Network on the main menu) has no game modes. Use the CnCNet room.
- The co-op and challenge modes do not arrange their seats the way the CnCNet client does.
- The interface font draws Latin, Greek and Cyrillic only. In a Chinese Mental Omega install, game mode and option
  names are shown by their English names, but the game's own Chinese texts (country and map names) show as boxes.
- The match runs in a second copy of the game and the lobby window hides until it ends.
- Two-player matches through a local tunnel were tested; longer matches with more players over the live CnCNet
  servers were not.

Report a problem with the room or a match in the OpenYR test channel and attach the newest file in the Debug folder
next to OpenYRGame.exe.
