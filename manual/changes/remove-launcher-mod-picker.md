---
title: Choose mods in the game instead of in the launcher
category: feature
release: 0.2.0
targets:
  - type: key
    id: Mods
    scope: client-settings
    effect: changed
credit: [MentalHomiega]
---

`OpenYR.exe` starts the game without asking which mod to use. Mods are chosen on the Mods page of the game's Options, which no longer has the "Ask which mod to use when OpenYR starts" check box. The launcher's `/PICKER`, `/NOPICKER` and `/SETMOD=` switches and the `ModPicker=` setting are gone.
