---
title: Stop the game crashing when an airfield dies under team aircraft
category: fix
release: 0.2.0
targets:
- type: system
  id: destruction-and-debris
  effect: changed
credit: [MentalHomiega]
---

The game crashed when an airfield was destroyed while aircraft of a team stood on it without ammunition. The dying aircraft asked the airfield to dock and the airfield called it in, over and over. The finale of the Mental Omega mission Fatal Impact could crash this way. The airfield no longer calls in an aircraft that refuses contact.
