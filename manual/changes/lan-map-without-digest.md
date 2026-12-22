---
title: Recognise a map without a digest that both LAN players have
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A LAN guest with the same `.yrm` or `.mpr` file as the host was not recognised as having it when the file has no `[Digest]`. The map was downloaded for each match, or the guest was refused when the map says `Official=yes`.
