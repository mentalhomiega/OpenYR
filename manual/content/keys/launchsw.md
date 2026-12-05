---
key: LaunchSW
summary: "Lists the superweapons that go off at the cell where this warhead bursts."
see_also: [LaunchSW.RealLaunch, LaunchSW.IgnoreInhibitors, LaunchSW.IgnoreDesignators, Money.Amount, "system:superweapons"]
when_omitted:
  kind: value
  value: "no superweapon is launched"
---

`LaunchSW` is a Phobos key. When a projectile with this warhead bursts, each listed superweapon fires for the house that fired the projectile, aimed at the cell of the burst. The weapons fire in the order listed, before the warhead deals its damage. A name that is not a superweapon type is ignored.

A weapon fires only if its [`Money.Amount`](/keys/money.amount/) can be paid; a negative amount is taken from the house, and a house with less money skips that weapon. Its [`SW.Deferment`](/keys/sw.deferment/) and messages apply as for a click. The shot is not checked against the weapon's [`SW.RequiresTarget`](/keys/sw.requirestarget/), [`SW.RangeMinimum`](/keys/sw.rangeminimum/) or [`SW.RangeMaximum`](/keys/sw.rangemaximum/).

By default the house must own the weapon and have it charged ([`LaunchSW.RealLaunch`](/keys/launchsw.reallaunch/)). A weapon that fires this way starts to recharge. Inhibitors and designators are described under [`LaunchSW.IgnoreInhibitors`](/keys/launchsw.ignoreinhibitors/) and [`LaunchSW.IgnoreDesignators`](/keys/launchsw.ignoredesignators/).

The key works for projectile warheads only; a warhead set off by an animation, a superweapon or another source does not launch anything.

```ini title="rulesmd.ini"
[MyBeaconWH] ; example Warhead
LaunchSW=MySpyPlaneSW
LaunchSW.RealLaunch=no
```
