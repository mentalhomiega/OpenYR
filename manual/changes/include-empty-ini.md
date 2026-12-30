---
title: Read an empty INI file as an empty one
category: fix
release: 0.2.0
targets:
- type: format
  id: ini-syntax
  effect: changed
credit: [MentalHomiega]
---

An INI file without a byte in it, such as one that a map or mod names in `[#include]`, adds nothing. The game read past the end of its text and could crash.
