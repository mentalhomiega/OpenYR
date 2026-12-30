---
title: Let players match whose mod.ini differs only in its description
category: fix
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit: [MentalHomiega]
---

A LAN or online match no longer refuses players who installed the same mod with different versions of OpenYR. The check compared the whole `mod.ini`, and the one OpenYR writes for Mental Omega gained a `Type` and a `Version` line over time. It now compares the keys that decide which files the game reads and how a lobby sets up a match, besides the rules, art and AI data as before.
