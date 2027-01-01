---
title: "Tell mods for Phobos from mods for Ares"
category: feature
release: 0.2.0
targets:
  - type: key
    id: PhobosRules
    scope: global-rules
    effect: added
credit: [MentalHomiega]
---

Behavior that Phobos changes without a key applies only to rules written for Phobos. The game recognizes them by the lists of types that Phobos adds, and `PhobosRules` decides where that is not enough.
