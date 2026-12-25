---
title: Replay default-mode matches without mode rules
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A match in the default mode against two or more computer players was replayed with the rules file of the Battle mode, under which the computer players made alliances the match never had, so the replay could go another way. A replay now starts without that file, as the match did.
