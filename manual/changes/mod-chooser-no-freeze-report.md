---
title: Send no freeze report while the mod file chooser is open
category: fix
release: 0.2.0
targets:
- type: key
  id: HangSeconds
  effect: changed
breaking: false
credit:
- MentalHomiega
---

The Windows file chooser for installing a mod no longer counts as a freeze. The game used to write a freeze report when the chooser stayed open for longer than `HangSeconds`.
