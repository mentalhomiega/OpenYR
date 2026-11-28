---
key: Burst.Delays
scope: weapontype
summary: "The wait in frames after each shot of this weapon's burst, for any firer except an aircraft."
see_also: [Burst, BurstDelay0, "ROF"]
when_omitted:
  kind: value
  value: "no delays (the stock wait applies)"
---

`Burst.Delays` is a Phobos key. It lists, in order, the wait in game frames after the first shot of the weapon's [`Burst`](/keys/burst/), after the second, and so on. A shot beyond the end of the list waits as long as the last entry, so `Burst.Delays=10` puts ten frames between every pair of shots. The wait after the last shot of the burst is still the weapon's [`ROF`](/keys/rof/#scope-weapontype).

An entry of `-1`, or any negative value, gives that shot the stock wait: the vehicle's [`BurstDelay0`](/keys/burstdelay0/) to `BurstDelay3` where it sets one, otherwise a random three to five frames. An entry of `0` is used as written. The list applies to vehicles, infantry and structures. An aircraft ignores it and keeps the stock wait.

```ini title="rulesmd.ini"
[MyTwinGun] ; example WeaponType
Burst=3
Burst.Delays=2,8 ; two frames after the first shot, eight after the second
```
