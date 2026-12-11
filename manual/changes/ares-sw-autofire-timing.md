---
title: Fire SW.AutoFire superweapons on the frame they are ready
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.AutoFire
  effect: changed
  scope: superweapontype
- type: key
  id: SW.AIRequiresHouse
  effect: changed
  scope: superweapontype
credit: [MentalHomiega]
---

A player's [`SW.AutoFire=yes`](/keys/sw.autofire/) weapon now fires on the frame it becomes ready. Before, it waited for the next check, which ran twice a second. A computer house's weapon that lists [`SW.AIRequiresHouse`](/keys/sw.airequireshouse/) and uses the `ParaDrop` or `DropPod` targeting mode now fires: those modes pick only empty cells, and the filter had rejected every one of them.
