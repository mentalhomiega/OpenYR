---
key: TeamMember.ConsideredAs
summary: "The types in whose place a team can take this unit from the map."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "none"
---

`TeamMember.ConsideredAs` is a Phobos key. A computer player does not build it for them.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
TeamMember.ConsideredAs=MTNK
```
