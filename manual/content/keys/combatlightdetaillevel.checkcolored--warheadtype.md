---
key: CombatLightDetailLevel.CheckColored
scope: warheadtype
summary: "Whether `CombatLightDetailLevel` also counts for the flash of warheads that set `CLDisableRed`, `CLDisableGreen` or `CLDisableBlue`."
see_also: [CombatLightDetailLevel, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[AudioVisual]`"
---

`CombatLightDetailLevel.CheckColored` is a Phobos key.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
CombatLightDetailLevel.CheckColored=yes
```
