---
key: GpuKeptDraws
scope: client-settings
label: GPU kept draws
when_omitted:
  kind: value
  value: "yes"
---

`GpuKeptDraws=yes`, the default, makes a map picture drawn with `GpuRender=yes` reuse what the picture before drew for a soldier, vehicle, animation or animated terrain object, when both pictures show the same game frame and the object, its place on the screen and the view have not changed. `no` draws every object again for every picture. The picture is the same either way; `yes` is faster when the game draws several pictures for each game frame.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. Aircraft, projectiles, structures and the indicators over objects are drawn again for every picture.
