---
key: DefaultToGuardArea.Modes
summary: "The weapon slots with which a `Gunner=yes` vehicle with `DefaultToGuardArea=yes` guards an area."
see_also: ["system:weapon-choice"]
when_omitted:
  kind: value
  value: "every slot"
---

`DefaultToGuardArea.Modes` is a Phobos key.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
DefaultToGuardArea.Modes=1,2
```
