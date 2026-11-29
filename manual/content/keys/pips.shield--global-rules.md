---
key: Pips.Shield
scope: global-rules
summary: "The pips.shp frames of a shield strength bar on an object that is not a building, for shield types that do not say."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "frame 16"
---

Set it in `[AudioVisual]` as one frame or as the frames for green, yellow and red; `-1` leaves the built-in frame 16. A shield type's [`Pips`](/keys/pips/) takes precedence. See [Strength bar](/systems/shields/#strength-bar).
