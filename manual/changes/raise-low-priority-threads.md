---
title: End freezes caused by a busy PC sooner
category: fix
release: 0.2.0
targets:
- type: key
  id: HangSeconds
  effect: changed
credit:
- MentalHomiega
---

The graphics driver works on threads of the lowest priority that share memory locks with the game. On a PC with every processor busy, such a thread could be stopped for about five seconds while it held a lock, and the game stood still for as long. When the main thread stands still for 0.15 seconds, the hang watchdog now raises the game's low-priority threads to normal until it goes on. `HangSeconds=0` turns this off as well.
