---
title: Keep a tunneling vehicle from digging in inside its war factory
category: fix
release: 0.2.0
targets:
- type: system
  id: ai-base-building
  effect: changed
credit: [MentalHomiega]
---

When a computer player's construction yard unpacks, its units are called to the base, also a vehicle that is still being built. A tunneling one, such as the Tyrant of Mental Omega, then dug in inside the war factory, and the match could freeze some time later. It is now left out of that call.
