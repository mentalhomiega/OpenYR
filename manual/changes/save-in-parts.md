---
title: Replays and automatic saves stop the game for less time
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A replay stops for a moment every minute to keep the state it goes back to, and a match does when it is saved automatically or when an objective is met. That state is now collected by several threads and finished while the game goes on. The saved games are the same.
