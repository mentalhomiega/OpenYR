---
key: Slaved.OwnerWhenMasterKilled
summary: "Who gets a slave when its miner is destroyed: `killer`, `master` for its old owner, or `neutral`."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "killer"
---

`Slaved.OwnerWhenMasterKilled` is a Phobos key. With `suicide` it dies.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
Slaved.OwnerWhenMasterKilled=master
```
