---
title: Rank copies of a sound under Limit as Yuri's Revenge does
category: fix
release: 0.2.0
targets:
- type: key
  id: Limit
  scope: sounds
  effect: changed
- type: key
  id: Control
  scope: sounds
  effect: changed
credit: [MentalHomiega]
---

[`Limit=`](/keys/limit/) now ranks the copies of a sound as Yuri's Revenge does. Copies within a tenth of the sound's `Volume=` in loudness count as equal, where before they had to be within one percent, and the `VShift=` draw no longer counts. Within one game update, a burst of equal copies past the limit no longer stops the copies asked for earlier in that update when the sound has `INTERRUPT`; the later copies are refused. Without `INTERRUPT`, the last copies of the burst play.
