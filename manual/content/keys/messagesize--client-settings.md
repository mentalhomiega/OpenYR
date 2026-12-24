---
key: MessageSize
scope: client-settings
label: Message Size
see_also: [HudScale, InterfaceScale]
when_omitted:
  kind: value
  value: "0"
  note: The size is Auto.
---

`MessageSize=` sets the size of the messages at the top left of the map in percent of the size the [`InterfaceScale`](/keys/interfacescale/) gives the game's font, from 50 to 200. It covers chat, announcer and mission lines, and the chat line while it is typed. `0` is Auto: 150 percent where the interface scale is 1, as at 1920x1080 and below, and 100 percent from an interface scale of 1.5, as at 3840x2160. The key is read from the `[Options]` section of `RA2MD.INI`, and the Interface page of the settings sets it with the **Message Size** buttons.

A long message wraps before it reaches the build panel at every size. The key works in the modern and the classic interface and does not need [`HudFramework`](/keys/hudframework/). With `HudFramework=yes` it multiplies the messages' own [`Scale`](/keys/scale/).
