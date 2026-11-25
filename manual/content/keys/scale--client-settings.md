---
key: Scale
scope: client-settings
label: Size
see_also: [OffsetX, Opacity]
when_omitted:
  kind: value
  value: "100"
  note: The element has its natural size.
---

`Scale=` sets an element's size in percent of its natural size, from 25 to 400. It is written in the element's own section of `RA2MD.INI`: `[HudBuildPanel]`, `[HudSidebar]`, `[HudCommandBar]`, `[HudTimers]`, `[HudMessages]`, `[HudFps]`, `[HudFrameGraph]`, `[HudReplayLabel]` and `[HudPerfOverlay]`, and with [`HudSeparateParts`](/keys/hudseparateparts/) on, the build panel's parts `[HudButtonRow]`, `[HudRadar]`, `[HudReadouts]` and `[HudBuildArea]`. The element keeps the edge its placement holds, so the timers, held by their bottom edge, grow upward. For example, `Scale=200` in `[HudTimers]` draws the timers twice as large. The Interface page of the settings screen sets it when the element's corner handle is dragged or the plus and minus keys are pressed, or with the Size slider, and the element changes size on the screen at once. With [`HudFramework`](/keys/hudframework/) off, the old drawing ignores the key and the element stays at its default place.
