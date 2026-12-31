---
title: Reporting a problem
summary: The Report Problem window collects the logs of a problem in one zip, which the player can send, copy or keep.
category: troubleshooting
source_files:
  - code/report/reportsend.cpp
  - code/report/reportupload.cpp
related:
  - type: using
    id: crash-reports
  - type: using
    id: out-of-sync-reports
  - type: using
    id: debug-logging
---

## Opening the window

With the modern menus, **Report Problem** is in the pause menu of a game and on the result screen after a match. The classic menus have neither button. With both, the game opens the same window by itself:

- after a match that went out of sync, or in which the game recovered from a freeze;
- at the next start after a crash or a freeze that ended the game.

It asks about each crash, freeze or out-of-sync match once.

## The window

The box under "What went wrong?" takes up to 300 characters. The list below it names each file in the zip with its size, and each file that was left out.

| Button | What it does |
| --- | --- |
| Send | Uploads the zip to the OpenYR developers. The window then says whether it arrived. The game can go on meanwhile |
| Copy | Keeps the zip in the `Reports` folder and copies it, so that Ctrl+V attaches it in Discord |
| Open Folder | Shows the zip in the `Reports` folder |
| Close | Sends nothing |

A report goes to our server. When that does not answer, it goes through Cloudflare to a private channel of our Discord. If the window was closed before the answer came, the title menu shows the result.

## What a report holds

The zip holds the text the player typed, as `what-went-wrong.txt`, and these files:

- the debug log of the run the problem happened in;
- for a crash or freeze, the minidump and the text files of its folder in [`Exceptions`](/using/crash-reports/);
- for an out-of-sync match, this player's [out-of-sync report](/using/out-of-sync-reports/).

A full memory dump is never included. The zip is at most 4 MB. A file that would make it larger is left out, and a log over 8 MB is cut to its last 4 MB.

The logs hold player nicknames and details of the PC, such as its Windows version, processor and graphics card. Crash dumps and logs can also hold chat text and folder names.

An out-of-sync match is easiest to trace with the report of every player in it.

## Reports that could not be sent

A report waits in `Reports\pending` in the user folder until it has been sent. When no server answers, the next start of the game tries again. After three starts that failed, the report moves to the `Reports` folder and stays there. A report that a server refuses moves there at once.

## Settings

Two keys in the `[Options]` section of `RA2MD.INI` change this. The settings screens do not show them.

| Key | Default | Meaning |
| --- | --- | --- |
| `ReportUpload` | `ask` | `ask` opens the window for each crash, freeze and out-of-sync match. `always` sends those reports without asking. `never` neither asks nor sends, and the Report Problem window then has only Copy, Open Folder and Close |
| `ReportURL` | empty | The addresses to send to, separated by commas, tried in order. Empty uses our own two. `ReportURL=,` leaves none, so the window offers only Copy, Open Folder and Close |
