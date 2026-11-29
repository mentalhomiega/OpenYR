---
key: Promote.VeteranExperience
summary: "The experience, in ranks, an object gains after Promote.VeteranType changes its type."
see_also: [Promote.VeteranType, Promote.EliteType, "system:veterancy"]
when_omitted:
  kind: value
  value: "0.0"
---

`Promote.VeteranExperience` is added only when [`Promote.VeteranType`](/keys/promote.veterantype/) changed the object. `-1.0` takes the new veteran back to rookie; experience never falls below a rookie's. See [Changing type on promotion](/systems/veterancy/#changing-type-on-promotion). An Ares key.
