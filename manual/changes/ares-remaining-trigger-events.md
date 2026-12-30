---
title: Run the remaining Ares trigger events
category: feature
release: 0.2.0
targets:
- type: event
  id: TEVENT_UNDER_EMP_BY_HOUSE
  effect: changed
- type: event
  id: TEVENT_REMOVED_EMP
  effect: changed
- type: event
  id: TEVENT_REMOVED_EMP_BY_HOUSE
  effect: changed
- type: event
  id: TEVENT_DRIVER_KILLED
  effect: changed
- type: event
  id: TEVENT_DRIVER_KILLED_BY_HOUSE
  effect: changed
- type: event
  id: TEVENT_VEHICLE_TAKEN
  effect: changed
- type: event
  id: TEVENT_VEHICLE_TAKEN_BY_HOUSE
  effect: changed
- type: event
  id: TEVENT_ABDUCTS_SOMETHING_OF_HOUSE
  effect: changed
- type: event
  id: TEVENT_SUPER_DEACTIVATED
  effect: changed
- type: event
  id: TEVENT_REVERSE_ENGINEERED
  effect: changed
- type: event
  id: TEVENT_REVERSE_ENGINEERS_ANYTHING
  effect: changed
- type: event
  id: TEVENT_REVERSE_ENGINEERS_TYPE
  effect: changed
credit: [MentalHomiega]
---

Twelve trigger events of Ares that this engine only knew by number now happen: under EMP by a house (63), EMP removed (64, 65), driver killed (67, 68), vehicle taken (69, 70), abduction of a house's unit (74), super weapon deactivated (76) and the three of reverse engineering (78 to 80). Before, a trigger that waited for one of them never ran.
