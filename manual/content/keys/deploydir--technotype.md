---
key: DeployDir
scope: technotype
summary: "The facing a vehicle turns to before it deploys, from 0 for north to 7 for northwest."
see_also: ["system:deploying"]
when_omitted:
  kind: value
  value: "the game's"
---

`DeployDir` is a Phobos key. With `-1` it deploys as it stands.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
DeployDir=2
```
