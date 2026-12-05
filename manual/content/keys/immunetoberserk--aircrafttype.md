---
key: ImmuneToBerserk
scope: aircrafttype
summary: "Whether Psychedelic warheads, such as Chaos Gas, cannot drive an object of this type berserk."
see_also: [Psychedelic, ImmuneToPsionics, BerserkROFMultiplier]
when_omitted:
  kind: computed
  note: "Immune exactly when the object is immune to psionics: its type sets ImmuneToPsionics=yes or its rank gives it the PSIONICSIMMUNE ability."
---

With `ImmuneToBerserk=yes`, a [`Psychedelic=yes`](/keys/psychedelic/) warhead does not drive the object berserk, whatever its psionic immunity. With `ImmuneToBerserk=no`, such a warhead can drive it berserk even when it is [`ImmuneToPsionics=yes`](/keys/immunetopsionics/) or has the PSIONICSIMMUNE ability. The key changes nothing else that psionic immunity protects from, such as mind control. An Ares key.

```ini title="rulesmd.ini"
[MYTANK] ; a VehicleType
ImmuneToPsionics=yes
ImmuneToBerserk=no ; mind control cannot take it, but Chaos Gas can
```
