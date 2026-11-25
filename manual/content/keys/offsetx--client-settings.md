---
key: OffsetX
scope: client-settings
label: Horizontal position
see_also: [OffsetY, HudFramework]
when_omitted:
  kind: value
  value: "0"
  note: The element stands at its default place.
---

`OffsetX=` moves an element right by a number of interface units, or left below zero, from -4096 to 4096. It is written in the element's own section of `RA2MD.INI`: `[HudBuildPanel]`, `[HudSidebar]`, `[HudCommandBar]`, `[HudTimers]`, `[HudMessages]`, `[HudFps]`, `[HudFrameGraph]`, `[HudReplayLabel]` and `[HudPerfOverlay]`, and with [`HudSeparateParts`](/keys/hudseparateparts/) on, the build panel's parts `[HudButtonRow]`, `[HudRadar]`, `[HudReadouts]` and `[HudBuildArea]`. One unit is one pixel of the interface before `InterfaceScale` magnifies it, so one offset gives the same layout at every resolution. For example, `OffsetX=40` in `[HudTimers]` moves the timers 40 units right. The Interface page of the settings screen sets it when the element is dragged or moved with the arrow keys, or with the sliders under Position, and the element moves on the screen at once. With [`HudFramework`](/keys/hudframework/) off, the old drawing ignores the key and the element stays at its default place.
