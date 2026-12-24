---
title: Say what went wrong and send it from one report window
category: feature
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
- type: system
  id: multiplayer-score-screen
  effect: changed
credit:
- MentalHomiega
---

**Report Problem** in the pause menu and on the result screen now opens the window that a crash, a freeze or an out-of-sync match opens. The player types what went wrong and picks **Send**, **Copy** or **Open Folder**. The window lists the files of the zip and says that they hold player nicknames and details of the PC. Nothing is sent before the player presses Send, except with `ReportUpload=always`, which sends crash, freeze and out-of-sync reports without asking.

After Send the window says **Sending**, then **Sent** or **Could not be sent**. The game goes on meanwhile, and the window can be closed; the title menu then shows the result. A report that could not be sent can be copied from the same window. It is kept, and the next game start tries again.

The game and the launcher can try several receivers in turn. They move on when one gives no answer, shows a certificate that Windows does not trust or answers 5xx. A 4xx answer is a refusal and ends it. `ReportURL` in the `[Options]` section replaces the built-in list and can name several addresses, separated by commas. `ReportURL=,` leaves none, and the window then offers only Copy and Open Folder, as it does with `ReportUpload=never`.

What the player typed is in the zip as `what-went-wrong.txt`.
