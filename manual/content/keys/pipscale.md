---
key: PipScale
summary: The quantity the pip row under a selected object counts, and how many pips that row has.
see_also: [Passengers, Size, Ammo, Storage, MaxCharge, MaxPips, Pip, "system:transports"]
when_omitted:
  kind: value
  value: none
---

`PipScale` chooses what the pip row under a selected object counts, and sets the row's default length. Without a `PipScale` the row has no pips, so a transport or harvester shows nothing however full it is.

The row appears under a selected object and under the object beneath the mouse. It shows only for objects that the player or an ally owns, and for an enemy structure that one of the player's spies has entered. A player who has been given the whole map sees the row under every object, as [observers and coach mode](/systems/observers/) describes. A [garrisonable structure](/systems/garrisons/#pips) shows its rows to every player.

| Value | Row length | What fills it |
| --- | --- | --- |
| `Ammo` | [`Ammo`](/keys/ammo/) | remaining ammunition as a share of `Ammo`, drawn as filled markers with no empty ones behind them; at least one marker shows while any ammunition is left. [`PipWrap`](/keys/pipwrap/) arranges the markers in columns instead |
| `Tiberium` | 5 on a vehicle, 3 on a soldier | stored Tiberium as a share of [`Storage`](/keys/storage/). A structure draws nothing |
| `Passengers` | [`Passengers`](/keys/passengers/) | the passengers on board |
| `Power` | 10 | nothing is drawn |
| `Charge` | 8 | a vehicle's charge as a share of [`MaxCharge`](/keys/maxcharge/) |
| `MindControl` | the primary weapon's `Damage` | the units the object holds, as lit pips, and a red pip after the row while it holds more than it should |

[`MaxPips`](/keys/maxpips/) replaces these lengths. The `Ammo` and `Passengers` rows stay capped by the type's `Ammo` and `Passengers` values.

This vehicle shows a five-pip row that fills as passengers board:

```ini title="rules.ini"
[MYAPC] ; a UnitType registered in [VehicleTypes]
Passengers=5
PipScale=Passengers
```

A structure under `Tiberium`, such as a refinery, shows no pips and no group number, whatever its `Storage`. When the rules declare [`[ArmorTypes]`](/systems/armor-types/), a structure under `Tiberium` with `Storage` above `0` shows its stored units as a vehicle does, gems in blue and every other type in yellow, unless it is a refinery or a `DockUnload=yes` structure without [`Refinery.UseStorage=yes`](/keys/refinery.usestorage/); it still shows no group number. On a structure, the `Power` row defaults to six pips per cell of footprint width, or to [`MaxPips`](/keys/maxpips/) where the type sets it, and draws no pips.

A type with [`Passengers`](/keys/passengers/) above zero always shows its passengers, whatever its `PipScale`. Each passenger fills as many pips as its [`Size`](/keys/size/#scope-aircrafttype), and at least one. A soldier's first pip has the color that [`Pip`](/keys/pip/) describes, a vehicle's first pip is blue, and any further pips of either are white. A type with [`Gunner=yes`](/keys/gunner/) shows its first pip apart from the others, with a gap of two pips after it. Free space is empty. The scale still sets the row's length, so passengers past the end of the row get no pip. A transport with `PipScale=Ammo`, for example, shows its passengers in a row sized by its ammunition.

A vehicle or soldier set to `Tiberium` shows gems, the second Tiberium type, as blue pips from the left, then every other type as yellow pips. A soldier's row starts 11 pixels further right than a vehicle's.

Omitting the key keeps the value an earlier rules file set. A value that matches none of the [pip scales](/reference/enums/pip-scale/) replaces it with none, which removes the row.
