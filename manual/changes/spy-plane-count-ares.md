---
title: Send one spy plane in Ares rules
category: fix
release: 0.2.0
targets:
- type: key
  id: SpyPlane.Count
  scope: superweapontype
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, a `Type=SpyPlane` weapon that names no [`SpyPlane.Type`](/keys/spyplane.type/) sends `SpyPlane.Count` planes, one by default. It used to send one for each entry of `AllyParaDropInf`.
