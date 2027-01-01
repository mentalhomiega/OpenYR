---
title: Base defense teams leave neutral structures alone
category: fix
release: 0.2.0
targets:
- type: key
  id: IsBaseDefense
  effect: changed
  scope: teamtype
credit: [MentalHomiega]
---

The infantry of a computer player's team with `IsBaseDefense=yes` no longer picks an insignificant neutral structure to garrison or capture when it looks for a target, as in Yuri's Revenge. This shows in games with `AttackNeutralUnits=yes`, since other games leave neutral houses out of the search.
