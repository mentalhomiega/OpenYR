---
title: Let a click fire a super weapon that waits for an attack
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.AITargeting.Constraints
  scope: superweapontype
  effect: changed
- type: key
  id: SW.UseAITargeting
  scope: superweapontype
  effect: changed
credit:
- MentalHomiega
---

The `attacked`, `lowpower`, `lightningstorm_inactive` and `dominator_inactive` conditions of [`SW.AITargeting.Constraints`](/keys/sw.aitargeting.constraints/) no longer hold back a player's own click under `SW.UseAITargeting=yes`.
