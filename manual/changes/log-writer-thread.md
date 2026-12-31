---
title: Write the debug log on a thread of its own
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The debug log is written by a thread of its own, so the game no longer stands still when the disk is busy. Up to 1 MB of lines wait for the disk; when that is full, the game waits as it did before. A crash report, a hang report, a problem report and the end of the game write the waiting lines first. If the game is ended from outside, as with Task Manager, while the disk is not answering, the lines still waiting are lost. When writes fail, as on a full disk, the lines are kept and tried again, and the log says how many are missing if more than 1 MB piled up.
