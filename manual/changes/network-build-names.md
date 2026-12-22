---
title: Tell two versions of OpenYR apart in every network game
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

A LAN host, a match started by the CnCNet client and a room of the built-in online lobby now compare the same build id: the commit, `-modified` for a changed tree, the platform and the version number. LAN and the CnCNet client compared the version number only, which every beta so far shares, so two betas could start a match together and go out of sync.

Two players on different versions are refused before the match, and the message names both and says who has to update: "The host has Beta 37.1. You have Beta 37. Update OpenYR to play together." The version whose commit is older has to update. A LAN host sees the same in its chat. In the online lobby the host's notes beside the players give the version's name in place of its commit.

A Beta 37 player who asks to join a newer LAN host reads "Your game version is outdated." A newer player who asks to join a Beta 37 host reads that the host has an older version and must update. In a match from the CnCNet client, the Beta 37 player reads that the other runs game build 0.2.2 and that his own is 0.2.0.

A player whose rules, art or AI files differ while the build and mods are the same is refused with "Your game files differ from the host's." The old text sent him to www.westwood.com.
