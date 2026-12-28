---
key: PacketLog
scope: client-settings
label: Packet log
when_omitted:
  kind: value
  value: "no"
---

`PacketLog=yes` records when each packet, game frame and wait of a network match happens, as the `-PACKETLOG` command-line switch does. Each match gets its own `PACKETS_<date>_<time>_<process>.BIN` file in the `Debug` folder beside the game executable. A resumed network game starts a new file. The game deletes these files when they are older than 14 days.

For a game frame that ran more than 3 ms over its time, the file also holds how long each part of it took, such as the computer players, the drawing or a save.

The file holds times, packet numbers and player numbers. It holds no names, addresses, chat or orders.

`scripts/packet_waits.py` in the source code reads the files and says what caused each wait, such as a lost packet or a slow frame. Turn the setting on for every player of the match and give the script all of their files. One player's file alone shows only some of the causes.

The game reads the setting at startup, and the options screens leave it as the file has it. Players with and without it can play together.

```ini title="RA2MD.INI"
[Options]
PacketLog=yes
```
