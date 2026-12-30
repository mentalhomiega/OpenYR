---
title: Temporal weapons
summary: "How a temporal weapon freezes its target and erases it, and what makes it let go."
category: combat-targeting
keys:
  - Temporal
  - Warpable
  - WarpAway
  - ChronoSparkle1
  - OpenToppedWarpDistance
  - IsRadBeam
  - ChronoBeamColor
related:
  - type: system
    id: mind-control
  - type: system
    id: transports
---

An object whose primary weapon has a [`Temporal=yes`](/keys/temporal/) warhead erases what it hits instead of damaging it. The object gets this ability when it is placed on the map, from the primary weapon it has at that moment.

```ini title="rulesmd.ini"
[MYLEGIONNAIRE] ; example InfantryType
Primary=MyNeutronRifle

[MyNeutronRifle]
Damage=8            ; warp taken off the target each frame
Warhead=MyChronoBeam
IsRadBeam=yes       ; draws the beam in ChronoBeamColor

[MyChronoBeam]
Temporal=yes
```

## Freezing the target

When the shot hits, the target lets go of every object it holds by [mind control](/systems/mind-control/#letting-go), loses its [spawned aircraft and missiles](/systems/spawned-aircraft/), and is then frozen for as long as the warp lasts. A frozen object cannot move, fire or carry out orders, drops its target and destination, and lets go of any target it was itself warping. It is drawn half see-through, with [`ChronoSparkle1`](/keys/chronosparkle1/) playing beside it every 24 frames. Weapons other than temporal ones cannot fire at it. It also takes no damage from an ordinary hit, healing included; a forced hit, such as the base heal crate's, still applies.

A shot does not freeze a vehicle, soldier or aircraft that is off the ground layer, such as an aircraft in flight. Nor does it freeze anything of a [`Warpable=no`](/keys/warpable/) type, under the Iron Curtain or a force shield, or a vehicle still standing in the weapons factory it is in contact with, though it still frees what that object holds by mind control and takes its spawned craft. A firer that is itself being warped cannot start a warp.

## Erasing it

The warp starts at ten times the target type's [`Strength`](/keys/strength/#scope-aircrafttype), or less against a damaged target when the warhead sets [`Temporal.HealthFactor`](/keys/temporal.healthfactor/). Each frame it drops by the firer's weapon `Damage`, plus the weapon `Damage` of every other temporal firer on the same target, so several firers erase a target faster. When the warp runs out, [`WarpAway`](/keys/warpaway/) plays where the target stood and the target is removed, counting as a kill for the firer holding the warp at that moment. That firer earns the target's cost as [experience](/systems/veterancy/) twice: once for the erasure, even for an ally or a [`DontScore=yes`](/keys/dontscore/) type, and once under the usual rules for a kill. In a mod that declares armor types under `[ArmorTypes]`, as an Ares mod does, only the kill earns experience, so erasing an ally earns nothing. A structure's garrison is removed with it. An [`Abductor.Temporal=yes`](/keys/abductor.temporal/) weapon takes the target aboard at that point instead, where it can.

While a firer holds a warp, it does not fire at the same target again. A vehicle with a temporal weapon does not fire while it is under way.

## Letting go

A firer lets go of its target when it moves into another cell, when another of its shots hits, when a stop ends the attack it was ordered to make or it goes idle for another reason, or when it is destroyed or leaves the map, for example by boarding a transport. A firer riding an [open-topped transport](/systems/transports/#firing-from-an-open-topped-transport) also lets go once the target is more than [`OpenToppedWarpDistance`](/keys/opentoppedwarpdistance/) cells away, or the transport's own [`OpenTopped.WarpDistance`](/keys/opentopped.warpdistance/).

If other firers are still warping the target when the firer holding the warp lets go, the one that joined most recently takes over the warp left. Otherwise the target is freed unharmed.

A player is warned when one of their harvesters is warped. The first warp on a structure counts as an attack on it: its owner hears that the base is under attack, and the house's attacked triggers spring, unless the type is [`Insignificant=yes`](/keys/insignificant/) or the structure counts as a vehicle. An object that is erased is announced as any lost object is. A warped structure supplies and draws no power and its animations pause.
