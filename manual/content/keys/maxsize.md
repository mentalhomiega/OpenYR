---
key: MaxSize
summary: The largest Size of an object that may enter a tunnel network.
see_also: [Tunnel, Size, "system:tunnel-networks"]
when_omitted:
  kind: value
  value: "0"
---

`MaxSize` is a decimal number in a tunnel network's own section. An infantryman or vehicle whose [`Size`](/keys/size/) is larger cannot enter any entrance of the network; leaving does not check it. With `0`, nothing whose `Size` is above `0` enters. [Tunnel networks](/systems/tunnel-networks/) gives the other conditions. An Ares key.

```ini title="rulesmd.ini"
[SovTunnel] ; a network listed in [TunnelTypes]
MaxSize=2
```
