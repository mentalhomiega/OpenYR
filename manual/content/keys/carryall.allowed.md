---
key: Carryall.Allowed
summary: "Whether a carryall may lift a vehicle of this type."
see_also: [Carryall, Totable, Carryall.SizeLimit, Organic, NonVehicle]
when_omitted:
  kind: context-dependent
  note: "In Ares rules, no for a type with `Organic=yes` or `NonVehicle=yes` and yes otherwise; outside Ares rules, yes."
---

`Carryall.Allowed` is an Ares key for a vehicle type. It decides whether an aircraft with [`Carryall=yes`](/keys/carryall/) may pick the vehicle up, both for the player's tote order and for a carryall already on its way to it. A type with [`Totable=no`](/keys/totable/) is never lifted, whatever this key says.

Without the key, Ares rules, which declare armor types in `[ArmorTypes]`, refuse a type with [`Organic=yes`](/keys/organic/) or [`NonVehicle=yes`](/keys/nonvehicle/), and other rules refuse none. Writing the key overrides that default either way; there is no value that brings the default back.

```ini title="rulesmd.ini"
[MYSHIP] ; a UnitType
Carryall.Allowed=no
```
