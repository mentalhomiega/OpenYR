---
key: Crit.SuppressWhenIntercepted
scope: warheadtype
summary: "With yes, a projectile shot down by an interceptor deals no critical hits."
see_also: ["system:critical-hits"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Crit.SuppressWhenIntercepted, which is no by default."
---

A projectile an [interceptor](/systems/interception/) shoots down bursts where it is unless it is deleted. With `yes`, that burst deals no critical hits, though [`Crit.ActiveChanceAnims`](/keys/crit.activechanceanims/) still plays. See [Which objects can be hit](/systems/critical-hits/#which-objects-can-be-hit).
