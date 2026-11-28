---
key: BuildTime.MinLowPower
summary: The lowest production speed for this type, in place of MinLowPowerProductionSpeed.
see_also: [MinLowPowerProductionSpeed, "system:power"]
when_omitted:
  kind: inherited
  note: "[General] MinLowPowerProductionSpeed."
---

`BuildTime.MinLowPower` replaces [`MinLowPowerProductionSpeed`](/keys/minlowpowerproductionspeed/) when a house builds this type, so the type can slow down more or less than others while its owner is short of power. The [production speed](/systems/power/#production) is worked out as for any other type, with this value in place of the `[General]` one. A value below `0` is the same as leaving the key out.
