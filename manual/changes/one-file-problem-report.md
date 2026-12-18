---
title: Report a problem from the pause menu
category: feature
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit: [MentalHomiega]
---

**Report a Problem** in the pause menu puts the game's log, its out-of-sync files and the files of a crash or freeze from this run in one zip, copies the zip so that Ctrl+V attaches it in Discord, and keeps it in the `Reports` folder. Nothing is sent. The question after a crash, freeze or out-of-sync match has the same choice as **Copy for Discord**. A report that could not be sent is now kept in `Reports` instead of being deleted after three game starts.
