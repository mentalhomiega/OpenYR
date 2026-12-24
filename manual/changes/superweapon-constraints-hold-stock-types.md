---
title: Hold the computer to SW.AITargeting.Constraints for every superweapon
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.AITargeting.Constraints
  effect: changed
credit: [MentalHomiega]
---

The computer now keeps [`SW.AITargeting.Constraints`](/keys/sw.aitargeting.constraints/) for a superweapon without [`SW.AITargeting`](/keys/sw.aitargeting/) too. Before, such a weapon was fired as soon as it was charged. In Mental Omega a computer player therefore called its paratroopers before it had an enemy.
