---
key: Heal.Delay
summary: "Minutes between Ares tiberium heal steps on this tiberium."
see_also: [TiberiumHealEnabled, TiberiumHeal, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[General]` `TiberiumHeal`."
---

`Heal.Delay` is an Ares key for a tiberium type, used with [`TiberiumHealEnabled=yes`](/keys/tiberiumhealenabled/): the minutes between heal steps for an object on this tiberium, in place of [`TiberiumHeal`](/keys/tiberiumheal/#scope-global-rules) in `[General]`. Healing steps fall on the frames that are a whole number of delays into the game. A value below 0 leaves the `[General]` value in charge.

```ini title="rulesmd.ini"
[Riparius] ; a tiberium type
Heal.Delay=0.5
```
