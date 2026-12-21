---
title: Prism tower support
summary: "How prism towers charge each other before a shot, and how much damage the support adds."
category: combat-targeting
keys:
  - PrismType
  - PrismSupportModifier
  - PrismSupportMax
  - PrismSupportDelay
  - PrismSupportDuration
  - DelayedFireDelay
  - IsAnimDelayedFire
related:
  - type: system
    id: target-selection
---

Structures of the [`PrismType`](/keys/prismtype/) type charge each other before they fire. When one is ready to fire at its target, it first recruits its owner's other towers of that type to beam support to it, and each one that does adds to the damage of its shot.

```ini title="rulesmd.ini"
[General]
PrismType=ATESLA
PrismSupportModifier=150%   ; each supporting tower adds 150% of the shot's damage
PrismSupportMax=8
PrismSupportDelay=45        ; frames a supporting tower rests afterwards
PrismSupportDuration=15     ; frames the support beam shows
```

## Recruiting support

While fewer than [`PrismSupportMax`](/keys/prismsupportmax/) towers support it, a tower that could fire instead recruits one more: the nearest tower of its owner's that is the same type, within the range of the firing tower's `Secondary` weapon, ready to fire, not charging, not attacking anything itself and not [drained](/keys/drainweapon/). Distance is the straight line between the two towers. A tower on low power or stunned can still be recruited. It recruits one tower per attack update. A recruited tower charges for its art's [`DelayedFireDelay`](/keys/delayedfiredelay/) frames and then draws a beam to the firing tower in its owner's house laser color, shown for [`PrismSupportDuration`](/keys/prismsupportduration/) frames and fading from full intensity to none over them. It then rests for [`PrismSupportDelay`](/keys/prismsupportdelay/) frames before it can fire or support again.

## The shot

When no more towers can be recruited, the firing tower charges for its own `DelayedFireDelay` frames and then fires its `Primary` weapon at its target, if it still can. A tower that is charging cannot start another shot or be recruited until the charge ends. While a tower charges, whether to fire or to support, its `ActiveAnim` gives way to its `SpecialAnim`, and the `ActiveAnim` returns when the `SpecialAnim` has played through. Its shot deals [`PrismSupportModifier`](/keys/prismsupportmodifier/) percent of the weapon's damage more for each tower that supported it, rounded down. The count of supporting towers is cleared when a shot spends it or when the tower is left without a target. A tower that cannot fire when its charge ends keeps the count for its next shot. With `PrismSupportModifier=150%`, two supporting towers make the shot deal four times its normal damage.

## Prism networks under Ares rules

When the rules declare [`[ArmorTypes]`](/systems/armor-types/), the `PrismForwarding.*` keys replace the support described above for every structure whose [`PrismForwarding`](/keys/prismforwarding/) role is not `no`. The role defaults to `yes` for the `PrismType` structure and `no` for every other one. The key names follow the Ares documentation's [prism forwarding](https://ares-developers.github.io/Ares-docs/new/buildings/prismforwarding.html) page; this section describes what this engine does with them.

A tower whose role lets it fire (`yes` or `attack`) gathers its whole network at once when it is ready to fire. It takes, nearest first, the towers that may feed it, then the towers that may feed each of those, level by level. A tower may feed another when all of these hold:

1. its role lets it support (`yes` or `forward`) and its [`PrismForwarding.Targets`](/keys/prismforwarding.targets/) list names the fed tower's type, or the list is empty and the two are of one type;
2. it belongs to the fed tower's owner, or it sets [`PrismForwarding.ToAllies=yes`](/keys/prismforwarding.toallies/) and its owner is allied with the owners of the fed tower and of the firing tower;
3. it is on the map and not being built or sold, rested, not charging, not attacking anything itself and not [drained](/keys/drainweapon/);
4. the straight line between the two is within the range of its [`PrismForwarding.SupportWeapon`](/keys/prismforwarding.supportweapon/) and not under that weapon's `MinimumRange`, where a `Range` of `-2` reaches any distance; without a support weapon, within its `Primary` weapon's range plus one cell.

Each tower takes at most its [`PrismForwarding.MaxFeeds`](/keys/prismforwarding.maxfeeds/) feeders, and takes them only while it is fewer than its [`PrismForwarding.MaxChainLength`](/keys/prismforwarding.maxchainlength/) links from the firing tower. The network holds at most the firing tower's [`PrismForwarding.MaxNetworkSize`](/keys/prismforwarding.maxnetworksize/) supporting towers. `MaxFeeds` and `MaxNetworkSize` default to `PrismSupportMax`, and `MaxChainLength` defaults to `1`, so only the firing tower takes feeders; `-1` lifts any of the three limits.

Every member charges for its own `DelayedFireDelay` frames, but the farthest members start first: each link nearer the firing tower waits [`PrismForwarding.ChargeDelay`](/keys/prismforwarding.chargedelay/) frames more, and the firing tower waits for the whole chain. A member then beams the tower it feeds. A support weapon with `IsLaser=yes` draws its laser, with the weapon's colors, `LaserDuration` and `LaserThickness`; otherwise one with `IsElectricBolt=yes` draws its electric bolt, with the weapon's bolt colors; otherwise one with `IsRadBeam=yes` draws a radiation beam in its owner's house colour with `Beam.IsHouseColor=yes`, else in its `Beam.Color`, or `RadColor` without one, for its `Beam.Duration` and with its `Beam.Amplitude`. A support weapon that is none of these draws nothing, and a member with no support weapon draws the stock house-colored beam. The beam starts at the art's `AlternateFLH0`, or `AlternateFLH1` while the member is elite; one that is unset or `0,0,0` gives the `Primary` weapon's mounting. A support weapon plays one of its `Report` sounds, and the member rests for the weapon's `ROF` frames, or `PrismSupportDelay` without one. A member with [`PrismForwarding.BreakSupport=yes`](/keys/prismforwarding.breaksupport/) whose role lets it fire, and that can fire at a target of its own when its charge ends, fires at that target instead.

The firing tower fires its `Primary` weapon, or its `Secondary` while it is [overpowered](/keys/overpowerable/). Its beam is 3 pixels thick, or 5 while it is supported, as in the stock network. [`PrismForwarding.Intensity`](/keys/prismforwarding.intensity/) on the firing tower changes the thickness of every beam in its network: a negative value is what a supported firing beam adds to its 3 pixels, and a positive value adds that many pixels to each beam for every link behind the tower that draws it. With `1`, the beams of the farthest towers keep their thickness, the next ones gain 1 pixel, and so on up to the firing beam.

The firing tower's shot adds every member's [`PrismForwarding.DamageAdd`](/keys/prismforwarding.damageadd/) to the weapon's damage, then multiplies the sum by 100% plus every member's [`PrismForwarding.SupportModifier`](/keys/prismforwarding.supportmodifier/), which defaults to `PrismSupportModifier`, and rounds down. Two members at 150% make 400%. [`[General] PrismSupportScale`](/keys/prismsupportscale/) scales each member's modifier. Negative values can make the shot heal its target.

## Other structures that charge

A structure that is not of the `PrismType` type but sets [`IsAnimDelayedFire=yes`](/keys/isanimdelayedfire/), such as the Tesla coil, charges the same way before each shot, with its `ActiveAnim` and `SpecialAnim` swapping as above. It recruits no support, and it fires whichever of its weapons it chose when the charge began.
