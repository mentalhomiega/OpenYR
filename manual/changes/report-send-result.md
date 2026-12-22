---
title: Tell the player whether a report was sent
category: feature
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
credit:
- MentalHomiega
---

After **Send**, the title menu says once whether the report arrived. When it did not, the message says that the report is kept in the `Reports` folder and gives the folder. A report that got no answer is sent again at the next start of the game. One that the server refused is not.

A player who leaves the game before the answer comes is told the next time the title menu opens. Reports sent with `ReportUpload=always`, and later tries of a report the player was told about, say nothing.
