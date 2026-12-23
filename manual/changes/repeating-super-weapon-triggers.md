---
title: Spring a repeating super weapon trigger once for each use
category: fix
release: 0.2.0
targets:
- type: event
  id: TEVENT_SUPER_ACTIVATED
  effect: changed
- type: event
  id: TEVENT_SUPER_NEAR_WAYPOINT
  effect: changed
credit:
- MentalHomiega
---

A repeating trigger with event 75 (super weapon activated) or 77 (super weapon activated near a waypoint) waits for the next use after it springs. It remembered the first use for good before and sprang again and again, which in the Mental Omega mission Hamartia counted one use as sixty and took the reinforcement powers away. A trigger with more events still remembers the use until the others are met.
