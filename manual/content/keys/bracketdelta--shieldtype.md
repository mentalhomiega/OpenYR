---
key: BracketDelta
scope: shieldtype
summary: "Pixels added to the height of the shield strength bar of an object that is not a building."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "0"
---

The bar sits three pixels above the object's health bar, moved by the object type's `PixelSelectionBracketDelta` and by this value. A negative value moves it up. Structures ignore it. See [Strength bar](/systems/shields/#strength-bar).
