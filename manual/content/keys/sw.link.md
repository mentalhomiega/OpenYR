---
key: SW.Link
summary: "Lists the superweapons that this one grants, charges or resets for the firing house."
see_also: [SW.Next]
when_omitted:
  kind: value
  value: "no weapon is linked"
---

`SW.Link` is a Phobos key. What happens to them is set by [`SW.Link.Grant`](/keys/sw.link.grant/), [`SW.Link.Ready`](/keys/sw.link.ready/) and [`SW.Link.Reset`](/keys/sw.link.reset/).

`SW.Link.RandomWeights0`, `SW.Link.RandomWeights1` and so on give each listed weapon a weight for a roll, and each roll then picks one weapon.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.Link=MyOtherSpecial
SW.Link.Grant=yes
SW.Link.Ready=yes
```
