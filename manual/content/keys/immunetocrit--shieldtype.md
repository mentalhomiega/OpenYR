---
key: ImmuneToCrit
scope: shieldtype
summary: "With yes, critical hits never land on an object while this shield is up."
see_also: ["system:critical-hits", "system:shields"]
when_omitted:
  kind: value
  value: "no"
---

While the shield is active, with strength left and, for a `Powered=yes` shield, its object powered, warheads' [`Crit.Chance`](/keys/crit.chance/) critical hits pass over the object behind it. A broken or unpowered shield gives no protection. See [Which objects can be hit](/systems/critical-hits/#which-objects-can-be-hit).
