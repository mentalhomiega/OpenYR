---
key: DebugMode
scope: client-settings
label: Debug mode
when_omitted:
  kind: value
  value: "no"
---

`DebugMode=yes` turns on the debug cheat commands for single-player games, which are campaign and skirmish games. The commands are in the Debug category of the keyboard options. Infinite Money, Unlock Everything, Instant Build, Reveal Map, Full Power, Invulnerable Units and Fast-Forward are toggles: each command switches its cheat on or off. Win Mission, Lose Mission, Charge Superweapons, Heal Selected, Promote Selected and Destroy Selected run once each. Debug Console opens or closes the debug console window.

The default keys are Ctrl+Shift+I for infinite money, Ctrl+Shift+U for unlock everything, Ctrl+Shift+B for instant build, Ctrl+Shift+V for reveal map, Ctrl+Shift+O for full power, Ctrl+Shift+G for invulnerable units, Ctrl+Shift+F for fast-forward, Ctrl+Shift+W for win mission, Ctrl+Shift+L for lose mission, Ctrl+Shift+K for charge superweapons, Ctrl+Shift+H for heal selected, Ctrl+Shift+E for promote selected and Ctrl+Shift+D for destroy selected and Ctrl+Shift+C for the debug console. A command gets its default key only when [`KEYBOARDMD.INI`](/formats/keyboard-ini/) binds neither that key nor that command.

With `no`, or in a multiplayer, network or playback game, the commands do nothing. Turning the setting off turns every toggle off. A new game or a loaded save starts with every toggle off. The first use of each cheat in a game is written to the debug log as `Debug cheat used:` followed by the cheat's name.

The debug console is a window over the game, in the style of the interface in use, from 1280x720 to 3840x2160. It opens with Debug Console, from the Open debug console button on the Debug tab of the settings while a game is running, and closes with the same key, its X button, or when Debug mode ends or a new game starts. The title bar drags it and it stays on the screen; its place and tab are kept until the game closes. The map takes no click inside it, and the game keeps running. Every switch shows ON or OFF in words and by which half of its badge is lit.

The General tab has the switches above, add 10,000 and 100,000 credits, reveal map, and Win and Lose, which ask first. The Combat tab has a damage multiplier from 1x to 100x for the damage your units and buildings deal, godmode, heal and promote for all your units or the selected ones, and destroy selected. The Superweapons tab lists every superweapon type with its cameo; a click gives you that weapon charged, and a weapon you had no building for is given as a one-time weapon. The Unit spawner tab lists every infantry, vehicle, aircraft, ship and structure type with its cameo, filtered by a search box and a kind. Pick a type, the owner (you, another player or neutral) and a count of 1, 5 or 10, then click the map to place it; a right click or Escape stops, and the footer says why a click was refused. The AI tab lists each computer player with its credits and its units, with switches that stop it starting production or starting attacks, a button that gives it 10,000 credits, and Stop all. Reset All turns every switch off and the multiplier back to 1x.

None of this is saved. A new game or a loaded save starts with every switch off, and with every switch off the game plays as it does with Debug mode off.

Full power makes the player's power count as full, so production runs at full speed and structures stay online. The raw power output shown on the sidebar does not change, and a blackout or a drained power plant still takes that plant offline.

Invulnerable units blocks damage to the player's units and buildings, and to those of a house the mission lets the player command (`PlayerControl=yes` in the map). Those units also cannot be erased by a temporal weapon, taken over by mind control, abducted or robbed of their driver. Healing still applies, trigger actions that destroy or hand over units still work, and other houses take damage as usual.

Heal selected restores full strength to the player's selected units and buildings. Promote selected raises the selected trainable units by one rank, from rookie to veteran and from veteran to elite. Destroy selected destroys the selected units and buildings through the normal death path, and invulnerable units does not stop it.

Fast-forward removes the frame limit that the game speed sets. The game logic run in each tick is unchanged, and turning the cheat off returns the game to the game speed. The game speed setting itself does not change.

While it is on, the Debug tab of the settings holds the switches for testing. The Game page of the settings has the same choice as its "Debug mode" switch. The settings are saved to `RA2MD.INI` when the options screens close.

```ini title="RA2MD.INI"
[Options]
DebugMode=yes
```
