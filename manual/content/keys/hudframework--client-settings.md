---
key: HudFramework
scope: client-settings
label: Document-drawn HUD
when_omitted:
  kind: value
  value: "no"
---

`HudFramework=yes` draws the superweapon and mission timers from an interface document instead of with code. The key is read from the `[Options]` section of `RA2MD.INI`, and the Interface page of the settings sets it with the switch **Document-drawn HUD (experimental)** under Advanced, or with the page's **Turn it on** button.

The timers show the same lines in the same place and colours, but in the interface font with a dark backing behind each line. The document is loaded when a game starts drawing frames after the change, and it is unloaded at the menus. With the key off, no document is loaded and the code draws the timers as before.
