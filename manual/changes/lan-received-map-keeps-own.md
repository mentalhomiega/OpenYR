---
title: Keep the player's own map when a LAN host sends one of the same name
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A LAN guest who had another version of the host's map lost their own file to it, and a map sent under the name of a mission or a stock map took its place in later games. The host's map now goes to the `Received Maps` folder beside the player's settings and is used for that match only. A map whose name the guest does not have is stored as before.
