---
key: Pips
scope: shieldtype
summary: "The pips.shp frames of the strength bar of a shield on an object that is not a building, for green, yellow and red."
see_also: ["system:shields", "Pips.Building", "Pips.Shield"]
when_omitted:
  kind: inherited
  note: "The [AudioVisual] Pips.Shield frames, then frame 16 of pips.shp."
---

One value draws that frame at every condition. Three values give the frames for green, yellow and red, where a shield is green above the share of its `Strength` that [`ConditionYellow`](/keys/conditionyellow/) sets, yellow above the [`ConditionRed`](/keys/conditionred/) share and red at or below it. A value of `-1` leaves that condition to the next source: the first value for yellow and red, then `Pips.Shield` in `[AudioVisual]`, then frame 16 of pips.shp.

The type's frames apply when the first value is set; a type that sets only `Pips=-1,-1,-1` follows `Pips.Shield`. See [Strength bar](/systems/shields/#strength-bar).
