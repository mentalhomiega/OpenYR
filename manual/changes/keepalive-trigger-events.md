---
title: Run trigger events 87 and 88 for KeepAlive objects
category: feature
release: 0.2.0
targets:
- type: event
  id: TEVENT_ALL_KEEPALIVES_DESTROYED
  effect: changed
- type: event
  id: TEVENT_ALL_KEEPALIVE_BUILDINGS_DESTROYED
  effect: changed
- type: key
  id: KeepAlive
  effect: changed
credit: [MentalHomiega]
---

Trigger events 87 (All KeepAlives destroyed) and 88 (All KeepAlive buildings destroyed) now hold while the named house owns no [`KeepAlive`](/keys/keepalive/) object, or no KeepAlive structure. Mental Omega's co-operative maps use event 88 to win or end a seat's base, so those triggers never sprang before. A structure with `DontScore=yes` no longer counts as KeepAlive by default.
