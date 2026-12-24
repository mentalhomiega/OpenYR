---
title: Keep a vehicle without a driver from firing
category: fix
release: 0.2.0
targets:
- type: key
  id: KillDriver
  effect: changed
credit: [MentalHomiega]
---

A vehicle that a `KillDriver=yes` warhead took from its owner stood on the `Guard` mission and could still fire at objects near it. It now stands on `Harmless`, as in Mental Omega under Ares, until another house takes it over.
