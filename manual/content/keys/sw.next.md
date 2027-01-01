---
key: SW.Next
summary: "Lists the superweapons that fire at the same cell after this one."
see_also: [SW.Link, LaunchSW]
when_omitted:
  kind: value
  value: "no other weapon fires"
---

`SW.Next` is a Phobos key. The weapons fire in the order listed. [`SW.Next.RealLaunch`](/keys/sw.next.reallaunch/) decides whether the house must own them. One shot sets off at most 16 weapons in turn, so two weapons that name each other do not go on forever.

`SW.Next.RandomWeights0`, `SW.Next.RandomWeights1` and so on give each listed weapon a weight for a roll, and each roll then fires one weapon.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.Next=MyOtherSpecial
SW.Next.RealLaunch=no
```
