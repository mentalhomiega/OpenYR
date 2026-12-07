---
title: Keep a player in the long game while they own a KeepAlive=yes object
category: fix
release: 0.2.0
targets:
- type: key
  id: KeepAlive
  effect: changed
credit:
- MentalHomiega
---

A player who owns a living object whose type says [`KeepAlive=yes`](/keys/keepalive/) is no longer defeated in the long game, even when that object is [`Insignificant=yes`](/keys/insignificant/) and nothing else is left. Before, only the short game honoured the key. Mental Omega's co-operative maps hand each seat such a flag building so that the seat is not defeated while its own objects arrive, and several of them ended at once.
