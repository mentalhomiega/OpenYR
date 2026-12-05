---
title: Read Ares += lines as additions to a list
category: feature
release: 0.2.0
targets:
- type: format
  id: ini-syntax
  effect: changed
credit:
- MentalHomiega
---

A line `+= value` in an INI file now adds the value to the end of its section, as in Ares, so each such line in a type list adds a type. Before, every `+=` line in a section replaced the one before it, so only the last was kept; the Mental Omega Gedo Edition rules add 142 list entries this way.
