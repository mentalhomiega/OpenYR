---
title: Firing geometry and beam weapons
summary: "Where a shot and its firing effects appear, the order in which one shot produces them, and which effects stop the weapon firing until they end."
category: weapons-projectiles
keys:
  - AmbientDamage
  - Anim
  - AttachedParticleSystem
  - BarrelAnimIsVoxel
  - Burst
  - BurstDelay0
  - BurstDelay1
  - BurstDelay2
  - BurstDelay3
  - Charges
  - ElitePrimary
  - EliteSecondary
  - FiringSyncFrame0
  - IsLaser
  - IsRailgun
  - IsSonic
  - LaserDuration
  - LaserInnerColor
  - LaserOuterColor
  - LaserOuterSpread
  - Lobber
  - PBarrelLength
  - PBarrelThickness
  - Primary
  - PrimaryFireFLH
  - PrimaryFirePixelOffset
  - RailgunDamageRadius
  - Report
  - ROF
  - SBarrelLength
  - SBarrelThickness
  - Secondary
  - SecondaryFireFLH
  - SecondaryFirePixelOffset
  - TurretOffset
  - UseFireParticles
  - UseSparkParticles
  - VoxelBarrelOffsetToBarrelEnd
related:
  - type: system
    id: projectile-flight
  - type: system
    id: particle-systems
  - type: system
    id: target-selection
  - type: system
    id: veterancy
---

One shot can produce a projectile, a laser beam or sonic wave, weapon particle effects, a firing animation, a sound, recoil, a spent round and a reload delay. These parts do not all appear at the same point on the firer, and some take their settings from a different weapon slot than the one that fired. As a result, a beam and the shell fired with it can leave from opposite sides of the same gun.

[Projectile flight and impact](/systems/projectile-flight/) covers the projectile after launch. This page covers the moment of firing.

## Weapon slots in brief

An object type has numbered weapon slots. [`Primary=`](/keys/primary/) fills the first and [`Secondary=`](/keys/secondary/) the second; turreted, gattling and troop-carrying types with several weapons fill more with the numbered `WeaponN` keys. Each slot has an elite version, such as [`ElitePrimary=`](/keys/eliteprimary/) and [`EliteSecondary=`](/keys/elitesecondary/), which an elite object uses in its place.

Each slot also holds a firing offset. These come from the type's image section in art.ini, not from rules.ini. The first slot uses [`PrimaryFireFLH`](/keys/primaryfireflh/) and the second uses [`SecondaryFireFLH`](/keys/secondaryfireflh/). An elite slot uses the `Elite` variant of its key, which defaults to the matching normal value. The barrel length and thickness keys are read into each slot, but no firing point or effect uses them, so they do not move anything.

Three substitutions can replace a whole slot, including its offsets. Each is checked every time the slot is used, so a promotion or a new upgrade applies from the next shot.

- An object at elite [rank](/systems/veterancy/#the-elite-weapons) uses the elite version of each slot. An elite slot with no weapon leaves its normal slot in use.
- A structure with upgrades plugged in takes each slot from the first upgrade type that has a weapon in that slot. It also takes that upgrade type's offsets for the slot. This replacement is checked before rank, so an upgrade's first-slot weapon also replaces the elite weapon.
- A [garrisoned](/systems/garrisons/) structure fires the weapon of the soldier whose turn it is, unless an upgrade supplies the slot.

On this page, **the firing slot** means the slot the shot was ordered from, after these substitutions. **The first slot** means slot one after these substitutions, so on an elite object it holds the elite primary weapon when the type has one.

This abridged example shows where the settings go. The weapons are named in rules.ini, and their offsets are set in art.ini under the type's image, which is the type's ID unless `Image=` names another:

```ini title="rules.ini"
[GunTower]
Primary=GunTowerGun    ; the weapon the first slot fires
Secondary=GunTowerBeam ; the weapon the second slot fires

[GunTowerGun]
Burst=2                ; alternates the shot between the two sides of the gun
```

```ini title="art.ini"
[GunTower]
PrimaryFireFLH=120,20,80   ; forward, lateral and height of the first slot's mounting
SecondaryFireFLH=140,0,60  ; the second slot's mounting, in the same three parts
```

## The shot, step by step

One shot runs the steps below in order. A step that ends the shot skips every later step, so no round is spent and no reload delay is set.

1. The firing slot must hold a weapon. An empty slot fires nothing.
2. Some weapons act without a projectile and end the shot here: a suicide weapon destroys the firer, a drain weapon starts draining, a disk laser draws its ring, and a spawner weapon sends its craft. If the weapon's warhead has a [`LimpetFactor`](/keys/limpetfactor/) above `0` and the target is a vehicle, infantry, aircraft or structure, no projectile is fired. If the firer's house has not yet marked that target, the target is marked, the weapon's [`Report`](/keys/report/) sound plays, and the firer is taken off the map. If that house has already marked the target, the shot ends and the firer stays.
3. The shot ends if this weapon's effect from an earlier shot is still alive. [Effects that hold the weapon shut](#effects-that-hold-the-weapon-shut) lists these effects.
4. The barrel starts turning to the elevation chosen for this target. A vehicle's barrel does not turn for its target; see the next section.
5. The projectile's damage is set. An [`IsSonic=yes`](/keys/issonic/) or [`UseFireParticles=yes`](/keys/usefireparticles/) weapon gives its projectile no damage. For any other weapon, a positive [`Damage`](/keys/damage/#scope-weapontype) is multiplied by the house's firepower bias, the object's firepower bias and its attached effects, then raised by the veteran firepower ability and the tank bunker bonus. Garrison and open-topped transport multipliers follow. Outside a garrison or transport, a zero or negative `Damage` is used unchanged.
6. The projectile is created and [launched from the mounting](/systems/projectile-flight/#what-the-shot-leaves-with). A laser, railgun or sonic weapon also creates its projectile here. The shot ends if the projectile cannot be created, if no ballistic arc reaches the target, or if the projectile cannot be placed at the mounting.
7. A turreted object recoils if its type sets [`TurretRecoil=yes`](/keys/turretrecoil/).
8. The projectile takes no [flight turn](/systems/projectile-flight/#the-turn) during firing. Its first turn comes later in this frame, when the turn order reaches it.
9. A `UseFireParticles=yes`, [`UseSparkParticles=yes`](/keys/usesparkparticles/) or [`IsRailgun=yes`](/keys/israilgun/) weapon starts its effect at the mounting. The railgun beam deals its damage now, before any later step; `IsRailgun` covers what it hits.
10. The burst counter advances, the reload delay is set from the advanced counter, and the counter returns to `0` after the last round of the burst.
11. The weapon's [`Report`](/keys/report/) sound plays at the mounting. A gattling object plays no `Report` here.
12. The firing animation from the weapon's [`Anim`](/keys/anim/) list appears at the mounting. A garrison shot shows the weapon's [`OccupantAnim`](/keys/occupantanim/) instead. It is attached to a firing vehicle, infantry or aircraft and moves with it. On a structure it stays where it appeared and is drawn with a depth adjustment.
13. An `IsSonic=yes` weapon creates its sonic wave, from the mounting to the target.
14. An `IsLaser=yes` weapon draws its beam, from the mounting to the target. On a structure, the beam also resets the turret's charge animation to its first frame. The structure then discharges its turret unless it has more than one round of [`Ammo`](/keys/ammo/) left, so every structure with the default unlimited `Ammo` discharges. [`Charges`](/keys/charges/) covers what that means for a charging weapon.
15. Ammunition is spent: the number of rounds in the weapon's `Ammo`, one by default, and always one for an aircraft.
16. If the target is an object a human player owns and the weapon is [`RevealOnFire=yes`](/keys/revealonfire/), the default, the firer reveals the area within three cells of itself to that player when it stands in that player's shroud or fog, or when it belongs to another house and that player has not yet discovered it. That player's own aircraft are exempt from the shroud and fog test. A shot at the ground reveals nothing. In a campaign, any player-controlled house counts as a human player here, and the tests use the player's own shroud, fog and discoveries.

The `Anim` list is indexed by the direction the object is firing only when it has eight entries. The entry is the one for that direction, rounded to eight directions. A list of 16, 32 or 64 entries also uses the entry for the direction when [`ExtendedAnimFacings=yes`](/keys/extendedanimfacings/) is set on the weapon. Otherwise, and for a list of any other length, the first entry is used on every shot. The first entry is for north-west, and the list continues clockwise, so on an eight-entry list the second entry is north and the third north-east.

Step 10 sets the reload delay after step 9 has started the weapon's effects. This lets the delay depend on whether an effect is alive; [The reload delay](#the-reload-delay) gives the result.

## The mounting

Every shot uses one point on the firer, the mounting. It is where the projectile is created and where its aim is measured from. Most parts of a shot start there too, as [What each part of a shot reads](#what-each-part-of-a-shot-reads) lists. It is [`TurretOffset`](/keys/turretoffset/) placed forward along the body, plus the firing slot's offset turned by the gun heading relative to the body. The turn is about the body's center, so the `TurretOffset` part does not turn with the gun. The barrel is not part of it, so the point stays in place while the gun elevates.

The gun heading, and whether the point tilts with the body, depend on the kind of firer:

| Firer | Gun heading | Mounting |
| --- | --- | --- |
| Vehicle with a turret | The turret facing | Tilts with the body on slopes |
| Vehicle without a turret | The body facing | Tilts with the body on slopes |
| Aircraft | The turret facing, whether or not it has a turret | Tilts with the body |
| Infantry | The body facing | Stays upright |
| Structure with a turret | The turret facing | Stays upright |
| Structure without a turret | The direction from its center to its target | Stays upright |

A passenger of an open-topped transport fires from its seat on the transport instead of from its own mounting. [Transports](/systems/transports/) describes the seats.

A carried aircraft or missile launched by a spawner leaves from the mounting of its launch slot, with [`SecondSpawnOffset`](/keys/secondspawnoffset/#scope-aircrafttype) added when that applies. [Spawned aircraft and missiles](/systems/spawned-aircraft/#launching) gives the slot.

A structure with soldiers garrisoned inside fires from the [`MuzzleFlash`](/keys/muzzleflash0/) point of the soldier whose turn it is. Otherwise, a structure can replace the mounting. The engine tests these cases in order and uses the first that applies:

1. A structure with a [`PrimaryFirePixelOffset`](/keys/primaryfirepixeloffset/) other than `65535,65535` uses that screen offset, projected onto the ground, for every slot. With [`PrimaryFireDualOffset=yes`](/keys/primaryfiredualoffset/), the mounting is instead the point described above with that offset added to it.
2. A [`BarrelAnimIsVoxel=yes`](/keys/barrelanimisvoxel/) structure places the mounting at the end of its voxel barrel, from [`VoxelBarrelOffsetToBarrelEnd`](/keys/voxelbarreloffsettobarrelend/). It moves as the barrel elevates.
3. Any other structure uses the point described above. When its turret is a voxel, the turret animation's screen offset is added to it.

The barrel's elevation is chosen from the first slot, whichever slot fires:

- A vehicle's barrel stays at its [`FireAngle`](/keys/fireangle/) elevation and does not aim at its target.
- A structure whose first-slot weapon has `IsLaser=yes` points its barrel straight at the aim point.
- An [`EMPulseCannon=yes`](/keys/empulsecannon/) structure solves a ballistic arc. If no arc reaches the target, it tries again with a launch speed a quarter higher.
- Every other object, aircraft and infantry included, solves a ballistic arc for its first-slot weapon. The barrel takes the high arc when that weapon is [`Lobber=yes`](/keys/lobber/), or when the target stands higher above the firer than it is away horizontally. `Lobber` on the second slot does not raise the barrel. The projectile itself still follows its own weapon's `Lobber`.

### How a burst alternates sides

The burst counter runs from `0` up to one less than the weapon's [`Burst`](/keys/burst/). When the counter is odd, the lateral part of the firing offset is reversed. A burst weapon therefore fires from two points on either side of the centerline, so its first and third shots use one side and its second and fourth use the other.

A structure with a voxel barrel uses its barrel offset instead. Its first shot comes from one side of that offset, its second from the other, and its third and later shots from the centerline.

A mounting named for one shot replaces both rules for that shot (Phobos). In the art section, `PrimaryFireFLH.Burst0`, `PrimaryFireFLH.Burst1` and so on give the mounting of the first, second and later shots of the primary weapon, counting from `0`, and the same suffix works on `SecondaryFireFLH` and, for a type with [`TurretCount`](/keys/turretcount/) above `0`, on `Weapon1FLH` and the other numbered keys. Each is an `X,Y,Z` offset used as written: its `Y` is not reversed on odd shots. The keys are read in order until one number is missing from both the normal key and its `Elite` form, such as `ElitePrimaryFireFLH.Burst0`. A missing normal key is the slot's own firing offset, and a missing elite key is the normal one. A shot past the end of the list uses the usual offset and its alternation.

:::caution[A burst weapon's beam and its shell can leave from opposite sides of the gun]
Step 10 advances the burst counter partway through the shot, so the parts of one shot are placed with two different counter values:

- **This shot's counter:** the projectile, the report sound, the firing animation, the fire, spark and railgun effects, and a sonic or magnetron wave when it is created.
- **The next shot's counter:** the laser beam, the electric bolt and the radiation beam. A sonic or magnetron wave is redrawn with the next shot's counter on each frame after it is created.

The two groups appear on opposite sides of the gun when one counter value is odd and the other even. With an even `Burst` that is every shot. With an odd `Burst` it is every shot except the last of each burst.

A structure with a voxel barrel reverses which barrel each group uses. Its mounting reads the previous counter value, so the first group comes from the barrel that fired the previous round, and the second group comes from the barrel of the current round.

A weapon is affected only if its `Burst` is above `1` and its lateral offset is not zero. `PrimaryFirePixelOffset` places every part at one point, unless `PrimaryFireDualOffset=yes` adds the firing offset to it.
:::

## What each part of a shot reads

Several parts of a shot take their settings from the first slot, not from the slot that fired. This matters when a wave weapon is in the second slot, or when the two slots have different offsets.

| Part of the shot | Appears at | Settings from |
| --- | --- | --- |
| The projectile, its damage and warhead | The mounting | The firing slot |
| The report sound | The mounting | The firing slot |
| The firing animation | The mounting | The firing slot |
| The electric bolt, including the start of a vehicle's first bolt while it lasts | The mounting | The firing slot |
| The fire and spark particle systems | The mounting | The firing slot |
| The railgun beam, its [`AmbientDamage`](/keys/ambientdamage/), warhead and [`AttachedParticleSystem`](/keys/attachedparticlesystem/) | The mounting | The firing slot |
| The radiation beam | The mounting | The firing slot |
| The sonic wave's `AmbientDamage` and warhead | The firing slot's mounting when created, then the first slot's mounting | The first slot |
| The laser beam's colors, spread and duration | The firing slot's mounting | The firing slot; on a structure, the first slot or the current turret's slot |
| The barrel elevation, including the high arc from `Lobber` | Not placed | The first slot |
| The reload delay | Not placed | The firing slot |

A structure's laser beam sorts with its render point by how far its mounting is drawn above that point. That adjust is never positive. A beam from any other object has no adjust.

A sonic wave starts at the mounting of the slot that fired it. From the next frame it is redrawn from the first slot's mounting. If the two slots have different offsets, a second-slot sonic wave therefore jumps one frame after it is fired. A [`UseFireParticles=yes`](/keys/usefireparticles/) stream also moves to the first slot's mounting, but only on frames when the firer has a target and is still turning. [Particle systems](/systems/particle-systems/#what-each-system-behavior-reads) covers how it follows the firer.

## Effects that hold the weapon shut

Four weapon effects stop an object from firing while they are alive:

- the fire stream of a [`UseFireParticles=yes`](/keys/usefireparticles/) weapon;
- the spark spray of a [`UseSparkParticles=yes`](/keys/usesparkparticles/) weapon;
- the railgun trace of an [`IsRailgun=yes`](/keys/israilgun/) weapon;
- the sonic wave of an [`IsSonic=yes`](/keys/issonic/) weapon.

The first three each occupy one of the object's [particle holds](/systems/particle-systems/#the-five-holds-an-object-keeps). An object has room for one sonic wave, so it can have only one alive at a time.

The object checks these effects in three places, with a different result each time:

1. **The other slot.** If the weapon in the slot that is not firing has a live effect, the object reports that it cannot fire at this target at all.
2. **The firing slot.** If the firing slot's weapon has a live effect, the object is treated as still reloading.
3. **The shot itself.** Step 3 of the firing sequence repeats the firing slot's check and ends the shot.

Each check asks only whether the hold is occupied, not what occupies it. This matters only for the spark hold, which a damaged object's sparks share with a spark weapon's spray. [Particle systems](/systems/particle-systems/#the-five-holds-an-object-keeps) covers the result.

Vehicles have one more gate, unrelated to effects. [`FiringSyncFrame0`](/keys/firingsyncframe0/) times the first round of each burst to the firing animation, and [`FiringSyncFrame1`](/keys/firingsyncframe1/) times the second round. A weapon without a burst uses `FiringSyncFrame0` for every round. While the firing animation is playing, the round is treated as still reloading until the animation reaches the named frame. It then fires even if the reload delay has not run out. Shots from the second slot are not timed this way.

A vehicle also has to point at its target before it fires: its turret, or its body if it has no turret, must face nearly toward the target, and a homing projectile allows a wider angle. A vehicle that is off turns toward the target first. An [`OmniFire=yes`](/keys/omnifire/) weapon skips this test, so the vehicle fires in any direction without turning. Visceroids and jellyfish never need to turn.

## The reload delay

The delay before the next shot comes from the first row that applies:

| The firer and its weapon | Frames until the next shot |
| --- | --- |
| A structure that had more than one round of [`Ammo`](/keys/ammo/) when it fired | 1 |
| The weapon is [`IsSonic=yes`](/keys/issonic/), whether or not a wave is alive, or is a fire, spark or railgun weapon whose particle hold is occupied | Exactly [`ROF`](/keys/rof/) |
| The burst has rounds left | The weapon's [`Burst.Delays`](/keys/burst.delays/) entry when it has one, except for an aircraft. Otherwise a random 3 to 5, or for a vehicle its own [`BurstDelay0`](/keys/burstdelay0/) after the first round, up to [`BurstDelay3`](/keys/burstdelay3/) after the fourth, when that entry is not `-1` |
| Any other shot | `ROF` multiplied by the house's rate-of-fire bias and the object's attached effects, plus a random 0 to 2, then shortened by the veteran rate-of-fire ability, a tank bunker or a garrison |

The third row sets the pace of the effect weapons. It skips the house bias, the burst delays and the random extra frames, and the effect blocks firing until it ends. The next shot therefore waits until both `ROF` has passed and the effect has ended. A structure with more than one round left matches the first row instead, so only the effect's lifetime paces it.
