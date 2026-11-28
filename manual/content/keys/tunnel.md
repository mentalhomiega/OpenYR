---
key: Tunnel
summary: The tunnel network this structure is an entrance to.
see_also: [MaxSize, Passengers, "system:tunnel-networks"]
when_omitted:
  kind: value
  value: none
---

`Tunnel` names a network listed in `[TunnelTypes]`. The structure then takes its owner's infantry and vehicles into the owner's hold in that network, which every entrance of the network the owner has shares, as [Tunnel networks](/systems/tunnel-networks/) describes. A name that no `[TunnelTypes]` entry lists makes the structure an ordinary one. An Ares key.

```ini title="rulesmd.ini"
[NATUNNEL] ; example BuildingType
Tunnel=SovTunnel
```
