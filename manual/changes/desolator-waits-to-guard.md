---
title: Let a Desolator dig in before it takes the next order
category: fix
release: 0.2.0
targets:
- type: key
  id: IsDesolator
  effect: changed
credit: [MentalHomiega]
---

An `IsDesolator` soldier told to deploy now waits for the end of its deploy animation before it guards. A computer team that repeats the order, such as one of a single Desolator, no longer gets the soldier to pack up and dig in at once.
