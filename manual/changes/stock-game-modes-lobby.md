---
title: Offer the stock game modes in the lobbies
category: feature
release: 0.2.0
targets:
- type: format
  id: spawn-ini
  effect: changed
credit:
- MentalHomiega
---

The Skirmish, LAN and online rooms now have a Game Mode list in a game without a mod that declares its own modes: Battle, Free For All, Unholy Alliance, Megawealth, Land Rush, Meat Grinder, Naval War and Team Alliance. Each mode plays under its own rules file, such as `MPDuelMD.ini`, and lists only its own maps, so a map no longer appears several times with a file name after it. Free For All takes the teams away, Team Alliance gives everyone one, and Unholy Alliance always starts with bases. The mode is kept in saves and replays. Battle is the default and plays as before.

The Cooperative mode and its maps are not offered yet.
