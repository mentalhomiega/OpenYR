---
key: Cloakable.Deployed
summary: "With yes, a soldier of this type cloaks itself only while deployed."
see_also: [Cloakable, Deployer, "Cloakable.Powered"]
when_omitted:
  kind: value
  value: "no"
---

With `Cloakable.Deployed=yes`, a soldier whose type is [`Cloakable=yes`](/keys/cloakable/), or who has the CLOAK ability, cloaks itself only while it is deployed, which needs [`Deployer=yes`](/keys/deployer/). It drops its cloak when it undeploys. A cloak generator still cloaks it either way. An Ares key.

```ini title="rulesmd.ini"
[MYSNIPER] ; an InfantryType
Deployer=yes
Cloakable=yes
Cloakable.Deployed=yes
```
