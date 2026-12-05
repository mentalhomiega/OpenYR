---
key: Passengers
scope: tunneltype
label: Tunnel network hold
summary: "The most objects a house's hold in a tunnel network takes."
see_also: [Tunnel, MaxSize, "system:tunnel-networks"]
when_omitted:
  kind: value
  value: "0"
---

`Passengers` is a whole number in a tunnel network's own section, the one its `[TunnelTypes]` entry names. Each object in the hold takes one place, whatever its [`Size`](/keys/size/), and all of a house's entrances to the network share the hold. With `0` nothing enters. [Tunnel networks](/systems/tunnel-networks/) gives the other conditions. An Ares key.

```ini title="rulesmd.ini"
[TunnelTypes]
0=SovTunnel

[SovTunnel]
Passengers=10
MaxSize=3
```
