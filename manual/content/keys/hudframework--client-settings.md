---
key: HudFramework
scope: client-settings
label: Movable HUD
when_omitted:
  kind: value
  value: "no"
---

`HudFramework=yes` draws the superweapon and mission timers, the messages, the frame rate counts, the command bar and the build panel from interface documents instead of with code, so that they can be moved and sized on the Interface page of the settings. The key is read from the `[Options]` section of `RA2MD.INI`, and the Interface page sets it with the **Enable** button of its Movable HUD row, or with the switch **Movable HUD** under Advanced.

The timers show the same lines in the same place and colours, but in the interface font with a dark backing behind each line. The document is loaded when a game starts drawing frames after the change, and it is unloaded at the menus. With the key off, no document is loaded and the code draws the timers as before.
