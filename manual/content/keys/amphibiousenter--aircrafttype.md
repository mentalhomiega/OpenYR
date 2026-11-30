---
key: AmphibiousEnter
scope: aircrafttype
summary: "Passengers can board a transport of this type while it stands on water."
when_omitted:
  kind: value
  value: "the [General] value"
---

`AmphibiousEnter` is a Phobos key for a vehicle with passenger seats. An idle transport that stands on water, or where the passenger cannot walk, normally drives to the passenger, and a passenger that was told to enter gives up its order at once. With `yes` a transport on water stays where it is and its passengers come to it, so a hover or amphibious vehicle can board a transport in open water. A passenger that cannot reach the transport's cell still makes the transport come to it.

```ini title="rulesmd.ini"
[MyAmphibiousAPC] ; example VehicleType
AmphibiousEnter=yes
```
