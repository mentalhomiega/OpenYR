---
key: Ammo
scope: aircrafttype
label: Rounds an object holds
summary: The number of shots a runtime instance holds, or the number of visitors a hospital or armory can admit.
see_also: ["system:repair"]
when_omitted:
  kind: value
  value: "-1"
---

Each object starts with a full pool of shots, unless its type sets [`InitialAmmo`](/keys/initialammo/). Each shot spends the rounds its weapon's [`Ammo`](/keys/ammo/#scope-weapontype) names, one by default, and an object with fewer rounds than its weapon needs cannot fire that weapon. An aircraft always spends one round a shot. A pool that starts below zero never reaches zero, so the default of `-1` gives an unlimited supply. `Ammo=0` leaves the object unable to fire at all.

How an empty pool refills depends on the object:

- A structure refills its whole pool as soon as it empties. In Ares rules, which declare [armor types](/systems/armor-types/), it regains one shot at a time as its `Reload` countdown runs out, and the countdown also starts when the structure is placed with less than its whole pool. Hospitals and armories are the exception described below.
- A vehicle or aircraft docked at a [`UnitReload=yes`](/keys/unitreload/) building regains one shot at a time. A [`ManualReload=yes`](/keys/manualreload/) vehicle can also refill its whole pool for free at a service depot.
- A vehicle regains one shot at a time as its [`Reload`](/keys/reload/) countdown runs out, and holds the countdown while it moves unless it has [`MobileFire=yes`](/keys/mobilefire/).
- An infantryman also regains one shot at a time as its `Reload` countdown runs out, moving or not, as under Ares. Yuri's Revenge never reloads infantry.
- An infantryman refills its whole pool when its fear wears off. A [`FraidyCat=yes`](/keys/fraidycat/) infantryman panics as it fires its last shot, so it recovers once it calms down. Other infantry stay empty until damage frightens them and they calm down again. A [`Fearless=yes`](/keys/fearless/) infantryman never refills.

On a [`Hospital=yes`](/keys/hospital/) or [`Armory=yes`](/keys/armory/) structure the value counts visits instead of shots. Each infantryman the building admits spends one point, the pool never refills, and the building turns visitors away once it reaches zero. Leaving the key unset gives exactly one visit. [Hospitals and armories](/systems/repair/#hospitals-and-armories) covers the admission.
