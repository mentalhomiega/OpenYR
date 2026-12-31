---
title: Refuse aircraft at a depot they cannot dock at
category: fix
release: 0.2.0
targets:
- type: system
  id: aircraft-operations
  effect: changed
- type: key
  id: Dock
  effect: changed
credit:
- MentalHomiega
---

An aircraft over a structure with `UnitRepair=yes` that its `Dock` list does not name now shows the refused pointer, as in Yuri's Revenge, so a Harrier cannot be ordered onto a Service Depot. It used to show the enter pointer and fly there. An airfield repairs and rearms its aircraft as before.
