---
title: Stop the hang watchdog when the game closes
category: fix
release: 0.2.0
targets:
- type: key
  id: HangSeconds
  effect: changed
credit: [MentalHomiega]
---

The hang watchdog kept timing the main thread while the game closed. On a busy PC, closing could take longer than `HangSeconds`, and the game then wrote a hang report and offered it at the next start. The check now ends when the game begins to close.
