---
title: Run Phobos's trigger events 600 to 606
category: feature
release: 0.2.0
targets:
- type: system
  id: phobos-scripting
  effect: changed
credit: [MentalHomiega]
---

Trigger events 600 (shield broken), 601 and 602 (house owns or does not own a type), 604 and 605 (a type enters a cell) and 606 (attached effect reaches the object) happen as Phobos documents them. Before, a trigger that waited for one never ran.
