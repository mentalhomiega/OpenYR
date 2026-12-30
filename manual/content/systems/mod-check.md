---
title: Mod check
summary: A host refuses a player who joins a LAN game with different mods from its own, and names the mods that differ unless the lists are too long to send.
category: multiplayer-networking
keys: []
related:
  - type: using
    id: mods
  - type: system
    id: network-packet-validation
---

A player who asks to join a LAN game sends the mods in force on that machine, in the order the game reads them. The host compares them with its own and refuses a player whose mods differ. The refused player sees a message naming the host's mods and which of them differ, each by its title when it is installed on this machine, and the host sees the same comparison in the lobby's message list, headed by the player's name. When a list is too long to send, the message says less about the difference; see Long lists below.

## What is compared

Each mod is sent as its folder's name with a hash of the `[Files]`, `[Archives]` and `[Lobby]` keys of its [`mod.ini`](/formats/mod-ini/) and of the rules, art and AI overlay files that file names. The other keys, such as the mod's name and version or its menu theme, may differ. The two machines must agree on all of these:

- the mods, matched by folder name without regard to case;
- the order of the mods;
- the hash of each mod.

Carriage returns are left out of the hash, so a file with Windows or Unix line endings is the same mod. A mod's other files, such as sprites, sounds and maps, are not hashed. Two players with a mod of the same name but different sprites are not told apart, and neither are two copies of one mod whose overlays match.

When both lists are sent in full, the message tells apart the mods a player lacks, the mods the player has that the host lacks, the mods whose files differ, and mods that are the same but in a different order.

## Players with no mods

A player with no mods sends an empty list, which is also what a build without this check sends. Such a player joins a host that has no mods, and is refused by a host that has some. A host from a build without the check does not compare anything, so a player with mods can still join it.

## Long lists

The list shares a packet field of 384 characters with its terminator. A list whose text does not fit is sent as the number of mods and one hash of the whole list. A list sent that way is still refused when it differs from the other list. The message then says that the lists differ and gives the number of mods in each such list. It does not say whether the names, the order or the files differ, and it names no mod from such a list. The mods of a list short enough to send in full are still named.

## Games the check does not cover

A game started from a launch file, such as one a [`SPAWN.INI`](/formats/spawn-ini/) describes, has no join step, and nothing compares the players' mods.

The rules, art and AI files of the players are also checked on their own when a player joins, and a difference there is refused with a general message that does not name a mod.
