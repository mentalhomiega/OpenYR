---
title: Offer only types a factory can build through the agent bridge
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The agent bridge's `options` listed types that no factory could build, such as `MAMM`, `WORMQ` and `CHRP` in Mental Omega, and accepted orders to produce them. It now lists and accepts only the types the sidebar offers.
