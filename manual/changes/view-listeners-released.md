---
title: Remove every listener of a closed screen
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The Keyboard page of the settings left its key and mouse listeners on its document when it was closed. The document was destroyed after the page, so the game read memory that was already freed, which could crash it when the settings were closed or a match loaded. A screen now removes all of its listeners when it closes.
