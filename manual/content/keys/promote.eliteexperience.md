---
key: Promote.EliteExperience
summary: "The experience, in ranks, an object gains after Promote.EliteType changes its type."
see_also: [Promote.VeteranType, Promote.EliteType, "system:veterancy"]
when_omitted:
  kind: value
  value: "0.0"
---

`Promote.EliteExperience` is added only when [`Promote.EliteType`](/keys/promote.elitetype/) changed the object. `-1.0` makes the new elite object a veteran and `-2.0` a rookie; experience never falls below a rookie's. See [Changing type on promotion](/systems/veterancy/#changing-type-on-promotion). An Ares key.
