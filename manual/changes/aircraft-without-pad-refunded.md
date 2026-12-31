---
title: Refund a finished aircraft that has no free pad
category: fix
release: 0.2.0
targets:
- type: system
  id: production
  effect: changed
- type: key
  id: AirportBound
  effect: changed
credit:
- MentalHomiega
---

An aircraft with `AirportBound=yes`, such as the Harrier, that is finished while no airfield has a free pad is now cancelled and its price paid back, as in Yuri's Revenge. This happens when an airfield is destroyed during the production. Before, the aircraft appeared at the edge of the map, had nowhere to land and crashed, and the money was lost.
