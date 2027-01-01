---
title: Read $Include sections and $Inherits entries
category: feature
release: 0.2.0
targets:
- type: command
  id: launch:include
  effect: added
- type: command
  id: launch:inheritance
  effect: added
credit: [MentalHomiega]
---

The launch option `-Include` reads the `[$Include]` section of every INI file in place of `[#include]`, and `-Inheritance` lets a section take the entries it lacks from the sections that its `$Inherits` entry names. Both follow Phobos.
