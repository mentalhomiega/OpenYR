---
title: Test runs open their network sockets to this PC only
category: internal
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A game run by the test harness now binds its LAN lobby and match sockets to 127.0.0.1, so a new test folder raises no Windows Firewall prompt. A normal game is unchanged.
