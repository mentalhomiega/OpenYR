---
key: VehicleThief.KillPilots
scope: infantrytype
summary: "How many of a vehicle's pilots this vehicle thief kills when it takes the vehicle, so they cannot escape it later."
see_also: [VehicleThief, VehicleThief.OneTime, Survivor.Pilots, "system:capture"]
when_omitted:
  kind: value
  value: "0"
---

`VehicleThief.KillPilots` is an Ares key for a [`VehicleThief=yes`](/keys/vehiclethief/) soldier. Each vehicle the soldier takes remembers that this many of its pilots were killed, and when the vehicle is destroyed later, that many fewer pilots try to escape it: the vehicle's pilot count from [`Survivor.Pilots`](/keys/survivor.pilots/) or the stock rule, less the killed ones, down to none. `-1` kills them all. A vehicle stolen more than once adds up the kills of every thief.

The count matters only when the vehicle's crew rolls to escape, which a vehicle does when no thief steps out of its wreck, as with [`VehicleThief.OneTime=yes`](/keys/vehiclethief.onetime/).

```ini title="rulesmd.ini"
[HIJACKER] ; example InfantryType
VehicleThief=yes
VehicleThief.OneTime=yes
VehicleThief.KillPilots=-1 ; nobody escapes a vehicle this soldier took
```
