---
key: MindControl.IgnoreSize
scope: aircrafttype
summary: "With no, this controller counts each unit by its MindControlSize instead of as one slot."
see_also: [MindControlSize, MultiMindControl.ReleaseVictim]
when_omitted:
  kind: value
  value: "the [General] value"
---

`MindControl.IgnoreSize` is a Phobos key for a mind controller. With `no`, each unit it holds fills [`MindControlSize`](/keys/mindcontrolsize/) of its control slots, and a unit that does not fit in the slots left is refused unless the controller lets go of units for it. With `yes`, every unit fills one slot.

When the type leaves the key out, the [`[General]` value](/keys/mindcontrol.ignoresize/#scope-global-rules) applies.
