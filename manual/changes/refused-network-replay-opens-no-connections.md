---
title: Open no connections when a replay of a network match is refused
category: fix
release: 0.2.0
targets:
- type: key
  id: RecordReplays
  effect: changed
credit:
- MentalHomiega
---

A replay of a network match that was refused after its match had loaded, for other rules than the recording's, went on to set the match's connections up before the menu came back. It now goes straight back to the menu.
