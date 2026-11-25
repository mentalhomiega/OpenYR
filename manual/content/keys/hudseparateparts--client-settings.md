---
key: HudSeparateParts
scope: client-settings
label: Separate build panel parts
see_also: [HudFramework, OffsetX, Visible]
when_omitted:
  kind: value
  value: "no"
  note: The build panel moves as one element.
---

`HudSeparateParts=yes` lets each of the four parts of the modern build panel be moved, sized, faded and hidden on its own: the buttons in `[HudButtonRow]`, the radar in `[HudRadar]`, the credits and power readouts in `[HudReadouts]`, and the build area (the power bar, the tabs, the cameo grid and the scroll buttons) in `[HudBuildArea]`, each with the keys [`OffsetX`](/keys/offsetx/), [`OffsetY`](/keys/offsety/), [`Scale`](/keys/scale/), [`Opacity`](/keys/opacity/) and [`Visible`](/keys/visible/). The key is read from the `[Options]` section of `RA2MD.INI`, and the Interface page of the settings sets it with the switch **Separate build panel parts (experimental)** under Advanced, which lists the parts under the build panel while it is ticked. It needs [`HudFramework`](/keys/hudframework/) on and the modern interface; the classic sidebar always moves as one element.

A part's offset counts from its place in the panel, so moving the panel moves its parts too, and a part at offset 0, size 100 and shown stays in the panel. For example, `OffsetY=564` in `[HudRadar]` at 1280x720 puts the radar in the bottom right corner of the screen, with its own frame; the panel then draws one frame round the buttons and another round the readouts and the build area, and the map takes clicks where the radar stood. With the key off, the parts' sections are ignored and the panel moves as one element.
