---
title: Make the country that a map's house names but no list holds
category: fix
release: 0.2.0
targets:
- type: key
  id: Country
  effect: changed
  scope: house-per-scenario
credit: [MentalHomiega]
---

A map house whose [`Country=`](/keys/country/#scope-house-per-scenario) is in neither the rules nor the map's `[Countries]` now gets a country of that name, as in Yuri's Revenge. Before, the triggers owned by that country had no house, its teams never came, and a trigger that waits for that house to be destroyed watched another house, so such a mission could not be won.
