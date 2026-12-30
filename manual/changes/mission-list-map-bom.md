---
title: Name missions whose map file starts with a byte order mark
category: fix
release: 0.2.0
targets:
- type: key
  id: MenuStyle
  scope: client-settings
  effect: changed
credit: [MentalHomiega]
---

The mission list finds the name of a map that a text editor saved with a UTF-8 byte order mark before its `[Basic]` section.
