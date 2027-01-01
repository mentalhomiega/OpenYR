---
key: Ammo.AutoDeployMaximumAmount
summary: "The vehicle deploys by itself when it has at most this many shots."
see_also: ["system:deploying"]
when_omitted:
  kind: value
  value: "none"
---

`Ammo.AutoDeployMaximumAmount` is a Phobos key. A simple deployer packs up and deploys again while it has them, so `Ammo.AddOnDeploy` has to take it out of the range.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
Ammo.AutoDeployMaximumAmount=3
```
