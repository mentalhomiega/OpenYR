---
key: Message.Activated.Owner
summary: "The CSF label of the message the firing player sees when this superweapon fires."
see_also: [EVA.Activated.Owner]
when_omitted:
  kind: value
  value: "no message"
---

`Message.Activated.Owner` is a Phobos key. It comes in addition to [`Message.Launch`](/keys/message.launch/).

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
Message.Activated.Owner=MSG:MySpecialFired
```
