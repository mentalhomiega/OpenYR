---
title: Skip a team script line that names a type out of range
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A script line that names a team, a script or a structure by a number past the end of its list crashed the game when a team reached it, as on a map made for a mod that is not on. The team now goes on with the next line, and the debug log names the line.
