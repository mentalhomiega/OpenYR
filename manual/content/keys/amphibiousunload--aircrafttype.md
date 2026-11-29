---
key: AmphibiousUnload
scope: aircrafttype
summary: "A vehicle transport of this type picks its unloading cells by the speed type of its first passenger."
when_omitted:
  kind: value
  value: "the [General] value"
---

`AmphibiousUnload` is a Phobos key for a vehicle with passenger seats. A transport normally chooses where to unload from the cells a soldier on foot can cross, so a transport in open water has nowhere to unload and cancels the order. With `yes`, the speed type of the passenger that leaves first decides: a hover or amphibious passenger can leave onto water cells next to the transport. The cell search around the transport is the same eight cells as without the key.

```ini title="rulesmd.ini"
[MyAmphibiousAPC] ; example VehicleType
AmphibiousUnload=yes
```
