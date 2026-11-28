---
key: Promote.EliteType
scope: infantrytype
label: Infantry type on promotion to elite
see_also: [Promote.VeteranType, Promote.EliteType, "system:veterancy"]
when_omitted:
  kind: value
  value: "none, so the soldier keeps its type"
---

`Promote.EliteType` names an infantry type. A soldier of this type becomes it on promotion to elite, then gains [`Promote.EliteExperience`](/keys/promote.eliteexperience/). A rookie that becomes elite at once takes only this change. [Changing type on promotion](/systems/veterancy/#changing-type-on-promotion) gives what the soldier keeps and when the change is refused. An Ares key.
