---
title: Report failed assertions of a test run without a box
category: internal
release: 0.2.0
targets:
- type: command
  id: launch:autotest
  effect: changed
credit: [MentalHomiega]
---

A failed assertion of a Debug build ends an unattended test run with a crash report. Before, the C runtime showed a message box and the run waited for an answer.
