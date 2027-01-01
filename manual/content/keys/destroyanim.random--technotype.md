---
key: DestroyAnim.Random
scope: technotype
summary: "Whether a vehicle has a random entry of `DestroyAnim`."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "yes"
---

`DestroyAnim.Random` is a Phobos key. With `no` and eight entries or more, its facing picks the entry. `[General]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
DestroyAnim.Random=no
```
