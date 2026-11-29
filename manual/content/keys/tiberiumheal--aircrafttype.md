---
key: TiberiumHeal
scope: aircrafttype
label: Heals on Tiberium
see_also: ["system:repair"]
when_omitted:
  kind: value
  value: "no"
---

Without Ares tiberium healing, the game reads this flag and counts it in the checksum, but nothing acts on it. An infantry, vehicle or aircraft of this type does not heal on Tiberium, and its destruction seeds no Tiberium. The `TIBERIUM_HEAL` ability from [`VeteranAbilities`](/keys/veteranabilities/) or [`EliteAbilities`](/keys/eliteabilities/) has no effect either.

With [`TiberiumHealEnabled=yes`](/keys/tiberiumhealenabled/) in `[General]`, an object of a type with yes mends on Tiberium as that page describes, and the type defaults to [`TiberiumRemains=yes`](/keys/tiberiumremains/).

For other healing, see [Repair](/systems/repair/).
