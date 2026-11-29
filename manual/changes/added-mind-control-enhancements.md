---
title: Add mind control slots, release and range limits (MultiMindControl.ReleaseVictim and others)
category: feature
release: 0.2.0
targets:
- type: key
  id: MultiMindControl.ReleaseVictim
  effect: added
- type: key
  id: MindControl.IgnoreSize
  effect: added
- type: key
  id: MindControlSize
  effect: added
- type: key
  id: MindControlRangeLimit
  effect: added
- type: key
  id: MindControlLink.VisibleToHouse
  effect: added
credit: [MentalHomiega]
---

Mind controllers can now let go of their oldest units to take a new one, count units by size, lose units beyond a range limit and show their links to chosen houses only, as in Phobos. Controllers without the keys work as before.
