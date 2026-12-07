---
key: RenderItems
scope: client-settings
label: Render items
when_omitted:
  kind: value
  value: "yes"
---

`RenderItems=yes`, the default, makes the game copy what the drawing of each terrain object and animation reads, such as its place, frame and lighting, into a render item at the end of every game frame, and draw trees, other terrain objects and animations from those items. `no` draws them from the game objects as before. The picture is the same either way.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. Other kinds of object are drawn from the game objects with either value. The map editor always draws from the game objects.
