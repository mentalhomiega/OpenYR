---
key: HudScale
scope: client-settings
label: HUD size
see_also: [HudFramework, Scale, InterfaceScale]
when_omitted:
  kind: value
  value: "100"
  note: The build panel, the command bar and the superweapon timers have the size the interface scale gives them.
---

`HudScale=` sets the size of the modern build panel, the command bar and the superweapon timers in percent of the size the [`InterfaceScale`](/keys/interfacescale/) gives them, from 50 to 200. The key is read from the `[Options]` section of `RA2MD.INI`, and the Interface page of the settings sets it with the **HUD size** buttons 100%, 125%, 150% and 200%. The value multiplies each element's own [`Scale`](/keys/scale/), so `HudScale=150` with `Scale=200` in `[HudTimers]` draws the timers three times as large as at 100 percent. The map keeps the screen's own detail, and clicks, tooltips and the parts of the panel that let clicks through to the map follow the shown size.

The key needs [`HudFramework`](/keys/hudframework/) on and the modern interface; the classic sidebar and the classic command strip keep their size. With the pixel art scaling filter the cameos are magnified to a whole multiple and sampled smoothly at a fractional size, so their pixels stay even; the button and tab icons keep the sampling the interface art has. The panel shows the most rows of cameos that fit above the bottom of the screen at its size.
