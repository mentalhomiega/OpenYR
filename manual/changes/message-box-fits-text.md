---
title: Show the whole text of a long message box
category: fix
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit:
- MentalHomiega
---

A message box grows to the height of its text, up to the height of the window. Before, its size was fixed at about four lines, and the rest was cut off without a sign. The question about a crash report lost its list of files and the note about player names, and a refused network match lost the end of its reason.
