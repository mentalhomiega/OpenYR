---
key: ImmuneToCrit
scope: aircrafttype
summary: "With yes, critical hits never land on the object."
see_also: ["system:critical-hits"]
when_omitted:
  kind: value
  value: "no"
---

`ImmuneToCrit` is a Phobos key. A warhead's [`Crit.Chance`](/keys/crit.chance/) critical hits pass over the object; its normal damage still applies. The `CRITIMMUNE` [veteran ability](/systems/veterancy/) gives the same immunity. See [Which objects can be hit](/systems/critical-hits/#which-objects-can-be-hit).
