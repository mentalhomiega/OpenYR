---
key: OffsetY
scope: client-settings
label: Vertical position
see_also: [OffsetX, HudFramework]
when_omitted:
  kind: value
  value: "0"
  note: The element stands at its default place.
---

`OffsetY=` moves an element down by a number of interface units, or up below zero, from -4096 to 4096. It is written in the element's own section of `RA2MD.INI`: `[HudBuildPanel]`, `[HudSidebar]`, `[HudCommandBar]`, `[HudTimers]`, `[HudMessages]`, `[HudFps]`, `[HudFrameGraph]`, `[HudReplayLabel]` and `[HudPerfOverlay]`, and with [`HudSeparateParts`](/keys/hudseparateparts/) on, the build panel's parts `[HudButtonRow]`, `[HudRadar]`, `[HudReadouts]` and `[HudBuildArea]`. For example, `OffsetY=-30` in `[HudTimers]` moves the timers 30 units up. The Interface page of the settings screen sets it when the element is dragged or moved with the arrow keys, or with the sliders under Position, and the element moves on the screen at once. With [`HudFramework`](/keys/hudframework/) off, the old drawing ignores the key and the element stays at its default place.
