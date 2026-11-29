---
key: Message.Color
scope: superweapontype
summary: "Prints the weapon's messages in a named color scheme."
see_also: [Message.FirerColor, "system:superweapons"]
when_omitted:
  kind: inherited
  note: The local player's color.
---

`Message.Color` names a color scheme declared in [`[Colors]`](/keys/color/). The weapon's messages, such as [`Message.Detected`](/keys/message.detected/) and [`Message.Ready`](/keys/message.ready/), are printed in that color for every player, in place of the local player's color. [`Message.FirerColor=yes`](/keys/message.firercolor/) wins over it, and a name that `[Colors]` does not list is ignored. An Ares key.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
Message.Color=DarkRed
```

See [Announcements](/systems/superweapons/#announcements).
