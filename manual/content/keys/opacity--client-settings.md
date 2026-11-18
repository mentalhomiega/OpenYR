---
key: Opacity
scope: client-settings
label: Opacity
see_also: [Scale, SidebarOpacity]
when_omitted:
  kind: value
  value: "100"
  note: The element is fully solid.
---

`Opacity=` sets how solid an element is, as a whole number of percent from 0 to 100. At 0 the map shows through it completely. It is written in the element's own section of `RA2MD.INI`: `[HudBuildPanel]`, `[HudSidebar]`, `[HudCommandBar]`, `[HudTimers]`, `[HudMessages]`, `[HudFps]`, `[HudFrameGraph]`, `[HudReplayLabel]` and `[HudPerfOverlay]`, and with [`HudSeparateParts`](/keys/hudseparateparts/) on, the build panel's parts `[HudButtonRow]`, `[HudRadar]`, `[HudReadouts]` and `[HudBuildArea]`. The build panel's value applies to the whole panel; the opacity of its background stays with [`SidebarOpacity`](/keys/sidebaropacity/). The Interface page of the settings screen sets it for the picked element, and the page's preview shows the result at once. With [`HudFramework`](/keys/hudframework/) off, the old drawing ignores the key and the element stays at its default place.
