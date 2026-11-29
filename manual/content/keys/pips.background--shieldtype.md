---
key: Pips.Background
scope: shieldtype
summary: "The SHP file whose frames are drawn behind the strength bar of an object that is not a building."
see_also: ["system:shields"]
when_omitted:
  kind: inherited
  note: "The [AudioVisual] Pips.Shield.Background file, then PIPBRD.SHP."
---

The bar's frame is the third frame of the file for a vehicle or aircraft and the fourth for infantry; a file of two frames or fewer gives its first and second. The frame shows while the object is selected. A name that does not end in `.shp`, or a file the engine cannot find, leaves PIPBRD.SHP. See [Strength bar](/systems/shields/#strength-bar).
