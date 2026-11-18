---
key: Visible
scope: client-settings
label: Show this element
see_also: [Opacity, HudFramework]
when_omitted:
  kind: value
  value: "yes"
  note: The element is shown.
---

`Visible=no` hides an element without losing its other settings, and `Visible=yes` shows it. It is written in the element's own section of `RA2MD.INI`: `[HudBuildPanel]`, `[HudSidebar]`, `[HudCommandBar]`, `[HudTimers]`, `[HudMessages]`, `[HudFps]`, `[HudFrameGraph]`, `[HudReplayLabel]` and `[HudPerfOverlay]`, and with [`HudSeparateParts`](/keys/hudseparateparts/) on, the build panel's parts `[HudButtonRow]`, `[HudRadar]`, `[HudReadouts]` and `[HudBuildArea]`. A hidden element draws nothing and takes no clicks. The Interface page of the settings screen sets it for the picked element, and the page's preview shows the result at once. With [`HudFramework`](/keys/hudframework/) off, the old drawing ignores the key and the element stays at its default place.
