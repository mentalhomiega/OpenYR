---
title: Give quick save and quick load keys and say when they cannot run
category: feature
release: 0.2.0
targets:
- type: command
  id: QuickSave
  effect: changed
- type: command
  id: QuickLoad
  effect: changed
credit: [MentalHomiega]
---

Quick Save is now on Ctrl+F5 and Quick Load on Ctrl+F9, in both control schemes. A keyboard file of yours gains the two keys unless it already binds those commands, or another command holds the key. When a save or load cannot run, such as during a mission's opening, the message list now says `Cannot save right now` or `Cannot load right now` instead of nothing.
