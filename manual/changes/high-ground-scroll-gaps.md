---
title: Draw high ground at the bottom edge of a scroll
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

When the view scrolls up on a map with very high ground, the cliff tops that come in no longer have small pieces missing. The game stopped looking for tiles too early below the part it drew, so the tops of the highest cliffs could keep what was on the screen before. We saw this on two Mental Omega missions, whose ground reaches 13 and 14 levels.
