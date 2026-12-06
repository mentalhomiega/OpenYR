---
key: BlockedPlacementCross
scope: client-settings
label: Cross on blocked building spots
summary: Draws a white cross over each cell where the building being placed cannot go.
see_also: [BlockedPlacementCross]
when_omitted:
  kind: value
  value: "yes"
---

With `BlockedPlacementCross=yes`, the default, each cell under the placement cursor where the pending building cannot be placed carries a white cross in addition to its red tint, so a blocked cell differs from a valid one by shape and not only by colour. With `no`, the cursor is the red and green squares alone, as in Yuri's Revenge.

The **Cross on blocked building spots** switch on the Accessibility settings page sets the key. A mod or map can force the cross on or off for every player with [`BlockedPlacementCross`](/keys/blockedplacementcross/#scope-global-rules) in `[AudioVisual]`, and that choice wins over this key. The cross changes only what the player sees, never the game.

```ini title="RA2MD.INI"
[Options]
BlockedPlacementCross=no
```
