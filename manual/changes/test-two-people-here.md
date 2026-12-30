---
title: Test scripts can play two people at one machine
category: internal
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A launch file with `PeopleHere=yes` seats the people of its `[Other1]` to `[Other7]` sections at the same machine, with no network, and the `seat` step says which of them the next orders come from. The game reads the key only under `-AUTOTEST`.
