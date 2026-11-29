---
key: DropPodTypes
summary: "The infantry types a Drop Pods superweapon without DropPod.Types drops."
see_also: [DropPod.Types, DropPodMinimum, "system:drop-pods"]
when_omitted:
  kind: value
  value: "none, so the elite E1 and E2"
---

`DropPodTypes` in `[General]` is an Ares key: a list of infantry types. Each soldier of a Drop Pods superweapon squad is one of them, picked at random with repeats allowed, so a type listed twice is twice as likely. A superweapon's own [`DropPod.Types`](/keys/droppod.types/) replaces the list, and with neither the squad is made of `E1` and `E2` with equal chance. A name that matches no object type is left out of the list, and a pick that lands on a type that is not infantry gives an `E1` or `E2` for that soldier.

```ini title="rulesmd.ini"
[General]
DropPodTypes=E1,E1,GGI
```
