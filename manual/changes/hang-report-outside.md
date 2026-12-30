---
title: Write the minidump of a stall from outside the game
category: fix
release: 0.2.0
targets:
- type: system
  id: crash-reports
  effect: changed
credit: [MentalHomiega]
---

After a stall of five seconds the game writes a report with a minidump. Windows holds every thread of the game while the minidump is written, and when one of them was in the middle of a request for memory the writer, which was a part of the game, waited for it for ever. A short stall then became a frozen game. A second copy of the program now writes the minidump, and the game goes on when it is done. The minidump of a crash is written in the same way.
