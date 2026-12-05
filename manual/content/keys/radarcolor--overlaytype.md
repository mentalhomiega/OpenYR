---
key: RadarColor
scope: overlaytype
label: Overlay preview color
when_omitted:
  kind: value
  value: "0,0,0"
---

A cell that holds an overlay takes this color on the map preview the game draws itself: the random map dialog's preview, and the preview it writes into a multiplayer map it saves. Write the value as three numbers for red, green and blue, each from 0 to 255. The in-game radar does not read it: it draws ore and gems in one light olive color, 170,170,130.

- A [`Tiberium=yes`](/keys/tiberium/#scope-overlaytype) overlay, such as ore or gems, is drawn in this color mixed with the ground color. A sparser patch shows more of the ground. Left black, the overlay takes the color of its artwork instead.
- Any other overlay, such as a wall or a fence, is drawn in the color of its artwork. This color is used only when the artwork's color is black or nearly black.
- A cell under a high bridge is drawn in the color of the `BRIDGE1` artwork, or in `BRIDGE1`'s `RadarColor` when that artwork's color is black.

A preview pixel that would come out black is drawn mid grey instead.

```ini title="rulesmd.ini"
[GEM01] ; example OverlayType
RadarColor=140,0,140
```
