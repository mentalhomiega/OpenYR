---
title: Animations of Phobos mods
summary: "The Phobos keys of animations: who sees them, the damage they do, what debris does where it lands, and where they are drawn."
category: rendering-presentation
keys:
  - VisibleTo
  - VisibleTo.ConsiderInvokerAsOwner
  - RestrictVisibilityIfCloaked
  - DetachOnCloak
  - Translucency.Cloaked
  - AnimDamage.DealtByInvoker
  - AnimDamage.ApplyFirepowerMult
  - Damage.DealtByInvoker
  - Damage.ApplyFirepowerMult
  - Damage.ApplyOncePerLoop
  - ExplodeOnWater
  - Warhead.Detonate
  - WakeAnim
  - SplashAnims
  - SplashAnims.PickRandom
  - ExtraShadow
  - DetachedReport
  - AnimCraterDestroyTiberium
  - Crater.DestroyTiberium
  - ConstrainFireAnimsToCellSpots
  - FireAnimDisallowedLandTypes
  - AttachFireAnimsToParent
  - SmallFireCount
  - SmallFireAnims
  - SmallFireChances
  - SmallFireDistances
  - LargeFireCount
  - LargeFireAnims
  - LargeFireChances
  - LargeFireDistances
  - XDrawOffset
  - XDrawOffset.ApplyBracketWidth
  - XDrawOffset.InvertBracketShift
  - XDrawOffset.BracketAdjust
  - XDrawOffset.BracketAdjust.Buildings
  - YDrawOffset.ApplyBracketHeight
  - YDrawOffset.InvertBracketShift
  - YDrawOffset.BracketAdjust
  - YDrawOffset.BracketAdjust.Buildings
  - XDrawOffset.ApplyBracketHeight
  - AttachedAnimPosition
  - Layer.UseObjectLayer
  - Tiled.Interval
  - Tiled.AlignToCenter
  - TheaterPalette
  - AltPalette.ApplyLighting
  - HideIfNoOre.Threshold
  - AttachedSystem
  - Trailer.SpawnDelay
related:
  - type: system
    id: warhead-effects
---

These keys come from Phobos and stand in the art file, in the section of the animation. An animation that sets none of them plays as before.

## Who sees an animation

[`VisibleTo`](/keys/visibleto/) names the players who see an animation, counted from its owner or, with [`VisibleTo.ConsiderInvokerAsOwner`](/keys/visibleto.considerinvokerasowner/), from the object that made it. [`RestrictVisibilityIfCloaked`](/keys/restrictvisibilityifcloaked/) hides it from enemies while its object is cloaked. Cloaking removes the animations on an object, except those with [`DetachOnCloak`](/keys/detachoncloak/)`=no`.

## Keyframes

`Translucency` and [`Translucency.Cloaked`](/keys/translucency.cloaked/) can change as the animation plays. Each keyframe has a value and the share of the animation at which it starts, or the number of a frame.

```ini title="artmd.ini"
[MYANIM]
Translucency.Keyframe0.Value=0
Translucency.Keyframe0.Percentage=0%
Translucency.Keyframe1.Value=75
Translucency.Keyframe1.Percentage=50%
Translucency.Keyframe2.Value=50
Translucency.Keyframe2.Absolute=20
Translucency.Interpolation=linear
```

`Interpolation=linear` moves the value evenly from one keyframe to the next, rounded down to 0, 25, 50 or 75. A map can drop the keyframes of the art file with `Translucency.Keyframe.ResetValues=yes`.

## Damage

The `Damage` of an animation counts as that of its owner. With [`Damage.DealtByInvoker`](/keys/damage.dealtbyinvoker/) it comes from the object that made the animation, and [`Damage.ApplyFirepowerMult`](/keys/damage.applyfirepowermult/) adds that object's firepower bonuses. [`Damage.ApplyOncePerLoop`](/keys/damage.applyonceperloop/) deals it once in each loop.

## Impacts

Flying debris and meteors explode on land and splash in water. [`ExplodeOnWater`](/keys/explodeonwater/) makes them explode there too, [`Warhead.Detonate`](/keys/warhead.detonate/) sets off all effects of their warhead, and [`WakeAnim`](/keys/wakeanim/) and [`SplashAnims`](/keys/splashanims/) change the splash. [`Crater.DestroyTiberium`](/keys/crater.destroytiberium/)`=no` spares the ore under a crater.

## Fires

An animation with `Scorch=yes` or `Flamer=yes` lights fires when one of its fire keys is set, or for all animations with [`AnimationFires`](/keys/animationfires/)`=yes`. A count, a list of animations, chances and distances can be set for small fires and, with `Flamer=yes`, for large ones. `Flamer=yes` lights up to two small fires and a large one, and `Scorch=yes` lights one small fire.

## Place

[`XDrawOffset`](/keys/xdrawoffset/) and [`YDrawOffset`](/keys/ydrawoffset/) move the picture. With `XDrawOffset.ApplyBracketWidth` and `YDrawOffset.ApplyBracketHeight` an animation on an object is drawn at the side and the top of its selection bracket instead. On an object with a shield it is drawn above the shield bar.

[`AttachedAnimPosition`](/keys/attachedanimposition/) puts an animation in the middle of its object or on the ground under it, and [`Layer.UseObjectLayer`](/keys/layer.useobjectlayer/) lets it share the object's layer, such as that of an aircraft. [`Tiled.Interval`](/keys/tiled.interval/) and [`Tiled.AlignToCenter`](/keys/tiled.aligntocenter/) set how an animation with `Tiled=yes` repeats.

[`TheaterPalette`](/keys/theaterpalette/) and [`AltPalette.ApplyLighting`](/keys/altpalette.applylighting/) choose its colors, and [`HideIfNoOre.Threshold`](/keys/hideifnoore.threshold/) the ore it needs.

## Particles and trails

[`AttachedSystem`](/keys/attachedsystem/) gives the animation a particle system that moves with it. [`Trailer.SpawnDelay`](/keys/trailer.spawndelay/) sets how often voxel debris leaves an animation behind.
