---
key: RadarVisible
summary: Whether an Insignificant object of a neutral house still draws a blip on the radar.
see_also: [Invisible, "system:cloaking"]
when_omitted:
  kind: value
  value: "no"
---

The radar draws no blip for an [`Insignificant=yes`](/keys/insignificant/) object whose owner is a [`MultiplayPassive`](/keys/multiplaypassive/) house, such as the civilian buildings and cars of the Neutral house. `RadarVisible=yes` lifts that rule, so the object draws once the ordinary [radar test](/systems/cloaking/#on-the-radar) plots it. The stock oil derricks, airports and other tech buildings use it. It does not show the object under shroud or fog of war, or while it is cloaked.

[`Invisible=yes`](/keys/invisible/) overrides it and keeps the object off the radar for every house. A BuildingType with [`InvisibleInGame=yes`](/keys/invisibleingame/) has `RadarVisible` forced back to `no`.
