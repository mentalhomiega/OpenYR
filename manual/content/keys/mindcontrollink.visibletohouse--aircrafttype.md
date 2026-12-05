---
key: MindControlLink.VisibleToHouse
scope: aircrafttype
summary: "Which players see the links between this controller and the units it holds."
see_also: [CanTargetHouses, "system:mind-control"]
when_omitted:
  kind: value
  value: "the [General] value"
---

`MindControlLink.VisibleToHouse` is a Phobos key for a mind controller. It lists the houses, as seen from the controller's owner, whose players see its links. It takes the names [`CanTargetHouses`](/keys/cantargethouses/) takes, such as `owner`, `team` or `all`. A link shows only while the controller or the unit is selected, or just after the capture, as usual.

When the type leaves the key out, the [`[General]` value](/keys/mindcontrollink.visibletohouse/#scope-global-rules) applies.
