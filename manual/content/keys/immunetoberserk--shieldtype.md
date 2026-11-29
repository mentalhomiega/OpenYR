---
key: ImmuneToBerserk
scope: shieldtype
summary: "With yes, a Psychedelic warhead no longer goes through the shield."
see_also: ["system:shields", "Shield.Penetrate"]
when_omitted:
  kind: value
  value: "no"
---

A `Psychedelic=yes` warhead normally goes through a shield to the object behind it. With `ImmuneToBerserk=yes` it hits the shield like any other warhead. Attackers can still aim it at the object unless its `Verses` against the shield armor is 0%. See [Taking hits](/systems/shields/#taking-hits).
